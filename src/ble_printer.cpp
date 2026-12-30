#include "ble_printer.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <string>

#include "ql_protocol.h"

BlePrinter g_ble;

namespace {

constexpr uint32_t kScanSeconds = 4;
constexpr uint32_t kChunkDelayMs = 2;
constexpr uint32_t kStatusPollIntervalMs = 15000;

const uint8_t kHandshakeFrame[8] = {0xDD, 0x00, 0x05, 0x04, 0x00, 0x00, 0xE5, 0xDD};
const uint8_t kStatusFrame[8] = {0xDD, 0x00, 0x05, 0x03, 0x00, 0x00, 0xE5, 0xDD};

std::string upperCopy(const char* s) {
  std::string out;
  if (!s) return out;
  while (*s) {
    out.push_back(static_cast<char>(toupper(static_cast<unsigned char>(*s))));
    ++s;
  }
  return out;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
  if (needle.empty()) return true;
  return upperCopy(haystack.c_str()).find(upperCopy(needle.c_str())) != std::string::npos;
}

bool equalsIgnoreCase(const char* a, const char* b) {
  if (!a || !b) return false;
  while (*a && *b) {
    if (tolower(static_cast<unsigned char>(*a)) != tolower(static_cast<unsigned char>(*b))) return false;
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

void setFailureState(const char* msg) {
  stateLock();
  stateData().blePhase = BLE_PHASE_ERROR;
  stateData().bleConnected = false;
  copyText(stateData().lastError, sizeof(stateData().lastError), msg);
  stateUnlock();
}

}  // namespace

bool BlePrinter::begin() {
  NimBLEDevice::init("BambuTagger-LabelBuddy");
  NimBLEDevice::setMTU(247);  // preferred ATT MTU; actual MTU is negotiated on connect
  logPrintf("BLE initialisiert (NimBLE, MTU-Wunsch 247)");
  return true;
}

void BlePrinter::ClientCallbacks::onConnect(NimBLEClient* pClient) {
  (void)pClient;
}

void BlePrinter::ClientCallbacks::onDisconnect(NimBLEClient* pClient) {
  (void)pClient;
  if (owner_) owner_->handleDisconnect();
}

void BlePrinter::handleDisconnect() {
  if (connected_) logPrintf("BLE-Verbindung zum CT221B getrennt");
  connected_ = false;
  handshakeDone_ = false;
  writeChar_ = nullptr;
  notifyChar_ = nullptr;
  notifyLen_ = 0;
  stateSetBleConnected(false);
}

void BlePrinter::dropClient() {
  writeChar_ = nullptr;
  notifyChar_ = nullptr;
  connected_ = false;
  handshakeDone_ = false;
  notifyLen_ = 0;
  if (client_) {
    if (client_->isConnected()) client_->disconnect();
    vTaskDelay(pdMS_TO_TICKS(60));
    NimBLEDevice::deleteClient(client_);
    client_ = nullptr;
  }
}

bool BlePrinter::isConnected() {
  return connected_ && client_ && client_->isConnected() && writeChar_ != nullptr;
}

void BlePrinter::disconnect() {
  dropClient();
  stateSetBleConnected(false);
  stateSetBlePhase(BLE_PHASE_IDLE);
}

bool BlePrinter::scanAndConnect() {
  stateSetBlePhase(BLE_PHASE_SCANNING);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  scan->setDuplicateFilter(false);
  scan->setMaxResults(24);

  NimBLEScanResults results = scan->start(kScanSeconds, false);
  const int count = results.getCount();

  const std::string filter = g_config.btName;
  const char* storedAddr = g_config.btAddr;
  NimBLEUUID vendorUuid{std::string(kServiceUuid)};

  bool found = false;
  int bestScore = -100000;
  NimBLEAddress bestAddr;
  int bestRssi = -127;
  std::string bestName;
  const char* bestSource = "";

  for (int i = 0; i < count; ++i) {
    NimBLEAdvertisedDevice dev = results.getDevice(static_cast<uint32_t>(i));
    const std::string name = dev.getName();
    const std::string addrStr = dev.getAddress().toString();
    const int rssi = dev.getRSSI();

    const bool addrMatch = storedAddr[0] != '\0' && equalsIgnoreCase(addrStr.c_str(), storedAddr);
    const bool nameMatch = !filter.empty() && containsIgnoreCase(name, filter);
    const bool serviceMatch = dev.haveServiceUUID() && dev.isAdvertisingService(vendorUuid);
    if (!addrMatch && !nameMatch && !serviceMatch) continue;

    int score = rssi;  // prefer stronger signal on ties
    const char* source = "Service";
    if (serviceMatch) score += 200;
    if (nameMatch) {
      score += 500;
      source = "Name";
    }
    if (addrMatch) {
      score += 2000;
      source = "Adresse";
    }
    if (score > bestScore) {
      found = true;
      bestScore = score;
      bestAddr = dev.getAddress();
      bestRssi = rssi;
      bestName = name;
      bestSource = source;
    }
  }

  scan->clearResults();
  if (!found) {
    char msg[96];
    snprintf(msg, sizeof(msg), "CT221B nicht gefunden (Filter '%s', %d BLE-Geraete im Scan)",
             filter.empty() ? "*" : filter.c_str(), count);
    setFailureState(msg);
    logPrintf("%s", msg);
    return false;
  }

  logPrintf("BLE-Ziel: %s [%s], RSSI %d dBm (Treffer ueber %s)", bestName.empty() ? "(ohne Namen)" : bestName.c_str(),
            bestAddr.toString().c_str(), bestRssi, bestSource);
  return setupConnection(bestAddr, bestRssi, bestName.c_str(), bestSource);
}

bool BlePrinter::setupConnection(NimBLEAddress addr, int rssi, const char* name, const char* source) {
  (void)source;
  stateSetBlePhase(BLE_PHASE_CONNECTING);

  client_ = NimBLEDevice::createClient();
  if (!client_) {
    setFailureState("BLE-Client konnte nicht erstellt werden");
    return false;
  }
  client_->setClientCallbacks(&callbacks_, false);
  client_->setConnectTimeout(8);

  if (!client_->connect(addr)) {
    char msg[96];
    snprintf(msg, sizeof(msg), "BLE-Verbindung zu %s fehlgeschlagen", addr.toString().c_str());
    setFailureState(msg);
    logPrintf("%s", msg);
    dropClient();
    return false;
  }

  NimBLERemoteService* service = client_->getService(NimBLEUUID(std::string(kServiceUuid)));
  if (!service) {
    setFailureState("CT221B-BLE-Service nicht gefunden (falsches Geraet?)");
    logPrintf("BLE-Service %s fehlt", kServiceUuid);
    dropClient();
    return false;
  }

  writeChar_ = service->getCharacteristic(NimBLEUUID(std::string(kWriteUuid)));
  if (!writeChar_) writeChar_ = service->getCharacteristic(NimBLEUUID(std::string(kAltUuid)));
  notifyChar_ = service->getCharacteristic(NimBLEUUID(std::string(kNotifyUuid)));
  if (!notifyChar_) notifyChar_ = service->getCharacteristic(NimBLEUUID(std::string(kAltUuid)));
  if (!notifyChar_) notifyChar_ = service->getCharacteristic(NimBLEUUID(std::string(kWriteUuid)));

  if (!writeChar_) {
    setFailureState("CT221B-BLE-Schreibcharakteristik nicht gefunden");
    dropClient();
    return false;
  }

  if (notifyChar_) {
    if (!notifyChar_->subscribe(true, &BlePrinter::notifyTrampoline)) {
      logPrintf("Warnung: BLE-Notifications konnten nicht aktiviert werden");
    }
  }

  client_->updateConnParams(12, 24, 0, 400);  // 15..30 ms interval, 4 s supervision timeout
  mtu_ = client_->getMTU();
  if (mtu_ < 23) mtu_ = 23;
  connected_ = true;
  handshakeDone_ = false;
  notifyLen_ = 0;

  char deviceName[40];
  copyText(deviceName, sizeof(deviceName), (name && name[0]) ? name : "CT221B");
  char canonicalAddr[20];
  if (!configNormalizeAddr(addr.toString().c_str(), canonicalAddr, sizeof(canonicalAddr))) {
    copyText(canonicalAddr, sizeof(canonicalAddr), addr.toString().c_str());
  }

  stateLock();
  RuntimeState& st = stateData();
  st.blePhase = BLE_PHASE_CONNECTED;
  st.bleConnected = true;
  copyText(st.bleDevice, sizeof(st.bleDevice), deviceName);
  copyText(st.bleAddr, sizeof(st.bleAddr), canonicalAddr);
  st.bleMtu = mtu_;
  st.bleRssi = rssi;
  st.battery = -1;
  st.ctStatus = -1;
  st.lastError[0] = '\0';
  stateUnlock();
  stateSetBleConnected(true);

  // Remember the address for faster reconnects (and in case the printer stops
  // advertising its name in scan responses).
  if (canonicalAddr[0] && !equalsIgnoreCase(g_config.btAddr, canonicalAddr)) {
    copyText(g_config.btAddr, sizeof(g_config.btAddr), canonicalAddr);
    configSave();
  }

  logPrintf("CT221B verbunden: %s [%s], MTU %u, Nutzlast %u Bytes", deviceName, canonicalAddr, mtu_,
            static_cast<unsigned>(mtu_ > 3 ? (mtu_ - 3 > 244 ? 244 : mtu_ - 3) : 20));

  // The Clabel app sends this short handshake right after connecting. The
  // printer also accepts TSPL without it, but sending it mirrors the vendor
  // app and makes the CT221B report battery/status notifications.
  vTaskDelay(pdMS_TO_TICKS(250));
  if (!writeChunks(kHandshakeFrame, sizeof(kHandshakeFrame))) {
    setFailureState("BLE-Handshake fehlgeschlagen");
    dropClient();
    return false;
  }
  handshakeDone_ = true;
  vTaskDelay(pdMS_TO_TICKS(150));
  requestStatus();
  lastStatusPollMs_ = millis();
  vTaskDelay(pdMS_TO_TICKS(150));
  return true;
}

bool BlePrinter::ensureConnected() {
  if (isConnected()) return true;
  if (client_) dropClient();
  if (stateSnapshot().bleConnected) stateSetBleConnected(false);
  return scanAndConnect();
}

bool BlePrinter::writeChunks(const uint8_t* data, size_t len) {
  if (!connected_ || !client_ || !writeChar_) return false;
  NimBLERemoteCharacteristic* wc = writeChar_;
  size_t chunkSize = mtu_ > 3 ? static_cast<size_t>(mtu_ - 3) : 20;
  if (chunkSize > 244) chunkSize = 244;
  if (chunkSize < 20) chunkSize = 20;

  size_t off = 0;
  while (off < len) {
    if (!client_ || !client_->isConnected()) {
      handleDisconnect();
      return false;
    }
    const size_t n = (len - off) < chunkSize ? (len - off) : chunkSize;
    int tries = 0;
    while (!wc->writeValue(data + off, n, false)) {
      if (!client_ || !client_->isConnected()) {
        handleDisconnect();
        return false;
      }
      if (++tries > 60) return false;
      vTaskDelay(pdMS_TO_TICKS(5));
    }
    off += n;
    if (off < len && kChunkDelayMs > 0) vTaskDelay(pdMS_TO_TICKS(kChunkDelayMs));
  }
  return true;
}

bool BlePrinter::writeSmall(const uint8_t* data, size_t len) {
  if (!isConnected()) return false;
  return writeChunks(data, len);
}

bool BlePrinter::printBitmap(const labelbuddy::TargetConfig& cfg, uint16_t widthBytes, uint16_t rows,
                             const uint8_t* bitmap, size_t bitmapLen) {
  if (!bitmap || bitmapLen != static_cast<size_t>(widthBytes) * rows) return false;
  if (!ensureConnected()) return false;

  const std::string header = labelbuddy::buildTsplHeader(cfg, widthBytes, rows);
  const std::string footer = labelbuddy::buildTsplFooter();
  if (!writeChunks(reinterpret_cast<const uint8_t*>(header.data()), header.size())) return false;
  if (!writeChunks(bitmap, bitmapLen)) return false;
  if (!writeChunks(reinterpret_cast<const uint8_t*>(footer.data()), footer.size())) return false;
  return true;
}

void BlePrinter::requestStatus() {
  if (!isConnected()) return;
  writeSmall(kStatusFrame, sizeof(kStatusFrame));
}

void BlePrinter::idlePoll() {
  if (!isConnected()) return;
  const uint32_t now = millis();
  if (now - lastStatusPollMs_ >= kStatusPollIntervalMs) {
    lastStatusPollMs_ = now;
    requestStatus();
  }
}

void BlePrinter::shutdownForOta() {
  if (client_) dropClient();
  connected_ = false;
  writeChar_ = nullptr;
  notifyChar_ = nullptr;
  stateSetBleConnected(false);
  NimBLEDevice::deinit(true);
  logPrintf("BLE fuer OTA freigegeben, Heap %u Byte", static_cast<unsigned>(ESP.getFreeHeap()));
}

void BlePrinter::notifyTrampoline(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool isNotify) {
  (void)chr;
  (void)isNotify;
  g_ble.handleNotify(data, len);
}

void BlePrinter::updateStateFromFrame(const uint8_t frame[9]) {
  const uint8_t type = frame[3];
  stateLock();
  RuntimeState& st = stateData();
  if (type == 0x81 && frame[2] == 0x01) {
    // Passive status frame: dd 00 01 81 00 01 <status> <check> dd
    st.ctStatus = frame[6];
  } else if (type == 0x83 && frame[2] == 0x05) {
    // Active status response: dd 00 05 83 00 01 <status> <battery> dd
    if (frame[7] <= 100) st.battery = frame[7];
    if (frame[6] == 0x20 || frame[6] == 0x04 || frame[6] == 0x05) st.ctStatus = frame[6];
  } else if (type == 0x86 && frame[2] == 0x05) {
    // Battery notification: dd 00 05 86 00 01 <battery> <check> dd
    if (frame[6] <= 100) st.battery = frame[6];
  }
  stateUnlock();
}

void BlePrinter::handleNotify(const uint8_t* data, size_t len) {
  if (!data || len == 0) return;
  for (size_t i = 0; i < len; ++i) {
    if (notifyLen_ < sizeof(notifyBuf_)) notifyBuf_[notifyLen_++] = data[i];
    // Resynchronise on the 0xDD frame delimiter and decode complete 9-byte frames.
    while (notifyLen_ > 0) {
      if (notifyBuf_[0] != 0xDD) {
        memmove(notifyBuf_, notifyBuf_ + 1, --notifyLen_);
        continue;
      }
      if (notifyLen_ < 9) break;
      if (notifyBuf_[8] == 0xDD) {
        updateStateFromFrame(notifyBuf_);
        const size_t rest = notifyLen_ - 9;
        if (rest > 0) memmove(notifyBuf_, notifyBuf_ + 9, rest);
        notifyLen_ = rest;
      } else {
        memmove(notifyBuf_, notifyBuf_ + 1, --notifyLen_);
      }
    }
    if (notifyLen_ >= sizeof(notifyBuf_)) notifyLen_ = 0;
  }
}
