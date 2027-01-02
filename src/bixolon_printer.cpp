#include "bixolon_printer.h"

#include "board.h"

#if LABELBUDDY_HAS_CLASSIC_BT

#include <BluetoothSerial.h>
#include <esp_bt.h>

#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <string>

#include "bixolon_protocol.h"
#include "ql_protocol.h"

namespace {

BluetoothSerial s_bt;

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool parseMac(const char* text, uint8_t out[6]) {
  if (!text) return false;
  char normalized[20];
  if (!configNormalizeAddr(text, normalized, sizeof(normalized))) return false;
  for (int i = 0; i < 6; ++i) {
    const int hi = hexNibble(normalized[i * 3]);
    const int lo = hexNibble(normalized[i * 3 + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i] = static_cast<uint8_t>((hi << 4) | lo);
  }
  return true;
}

}  // namespace

BixolonPrinter g_bixolon;

bool BixolonPrinter::begin() {
  // Bixolon only needs Classic BT (SPP). Release the BLE controller memory and
  // start the controller in Classic-only mode instead of dual mode (BTDM) to
  // leave more heap for WiFi, web UI and OTA. NimBLE does the same in the
  // CT221B path (releasing Classic memory instead).
  esp_bt_controller_mem_release(ESP_BT_MODE_BLE);
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_IDLE) {
    esp_bt_controller_config_t btCfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    btCfg.mode = ESP_BT_MODE_CLASSIC_BT;
    if (esp_bt_controller_init(&btCfg) == ESP_OK &&
        esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_INITED) {
      esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT);
    }
  }
  if (!s_bt.begin("BambuTagger-LabelBuddy", true)) {
    initialized_ = false;
    setFailure("Bluetooth Classic konnte nicht gestartet werden");
    logPrintf("FEHLER: Bluetooth Classic (Bluedroid) konnte nicht gestartet werden");
    return false;
  }
  // BluetoothSerial::setPin() waits on the SPP event group, which only exists
  // after begin(); calling it earlier asserts in xEventGroupWaitBits().
  if (g_config.bixolonPin[0] != '\0') {
    s_bt.setPin(g_config.bixolonPin);
  }
  initialized_ = true;
  logPrintf("Bluetooth Classic initialisiert (SPP-Master, Heap %u Byte)",
            static_cast<unsigned>(ESP.getFreeHeap()));
  if (g_config.bixolonAddr[0] == '\0') {
    logPrintf("Hinweis: Keine Bixolon-Bluetooth-Adresse konfiguriert - bitte in der Weboberflaeche suchen/eintragen");
  }
  return true;
}

void BixolonPrinter::setFailure(const char* msg) {
  stateLock();
  RuntimeState& st = stateData();
  st.blePhase = BLE_PHASE_ERROR;
  st.bleConnected = false;
  copyText(st.lastError, sizeof(st.lastError), msg);
  stateUnlock();
}

void BixolonPrinter::handleDisconnect() {
  if (connected_) logPrintf("Bixolon-Verbindung getrennt");
  connected_ = false;
  stateSetBleConnected(false);
  stateSetBlePhase(BLE_PHASE_IDLE);
}

bool BixolonPrinter::isConnected() {
  if (!connected_) return false;
  if (!initialized_ || !s_bt.connected(0) || !s_bt.hasClient()) {
    handleDisconnect();
    return false;
  }
  return true;
}

void BixolonPrinter::disconnect() {
  if (initialized_ && (s_bt.hasClient() || s_bt.connected(0))) {
    s_bt.disconnect();
  }
  connected_ = false;
  stateSetBleConnected(false);
  stateSetBlePhase(BLE_PHASE_IDLE);
}

bool BixolonPrinter::writeAll(const uint8_t* data, size_t len) {
  if (!data || len == 0) return true;
  if (!isConnected()) return false;

  // BluetoothSerial allocates one heap packet per write(); 1 KiB chunks keep
  // memory bounded while still filling the TX queue efficiently.
  constexpr size_t kChunk = 1024;
  size_t off = 0;
  while (off < len) {
    if (!isConnected()) return false;
    const size_t chunk = (len - off) < kChunk ? (len - off) : kChunk;
    int tries = 0;
    while (true) {
      const size_t n = s_bt.write(data + off, chunk);
      if (n == chunk) break;
      if (!isConnected()) return false;
      if (++tries > 100) return false;
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    off += chunk;
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  if (isConnected()) s_bt.flush();
  return true;
}

bool BixolonPrinter::connectNow() {
  if (!initialized_) {
    setFailure("Bluetooth Classic ist nicht initialisiert");
    return false;
  }
  uint8_t bdAddr[6];
  if (!parseMac(g_config.bixolonAddr, bdAddr)) {
    setFailure("Bixolon: Bluetooth-Adresse fehlt oder ist ungueltig");
    logPrintf("Bixolon: %s", "keine gueltige Bluetooth-Adresse konfiguriert");
    return false;
  }

  stateSetBlePhase(BLE_PHASE_CONNECTING);
  char addrText[20];
  copyText(addrText, sizeof(addrText), g_config.bixolonAddr);
  logPrintf("Verbinde mit Bixolon SPP-R200II [%s] (Kanal %s)...", addrText,
            g_config.bixolonChannel ? String(g_config.bixolonChannel).c_str() : "auto");

  const int channel = static_cast<int>(g_config.bixolonChannel);
  const bool ok = s_bt.connect(bdAddr, channel, ESP_SPP_SEC_ENCRYPT | ESP_SPP_SEC_AUTHENTICATE,
                               ESP_SPP_ROLE_MASTER);
  if (!ok) {
    char msg[96];
    snprintf(msg, sizeof(msg), "Bixolon-Verbindung zu %s fehlgeschlagen", addrText);
    setFailure(msg);
    logPrintf("%s", msg);
    return false;
  }

  connected_ = true;
  stateLock();
  RuntimeState& st = stateData();
  st.blePhase = BLE_PHASE_CONNECTED;
  st.bleConnected = true;
  copyText(st.bleDevice, sizeof(st.bleDevice), "Bixolon SPP-R200II");
  copyText(st.bleAddr, sizeof(st.bleAddr), addrText);
  st.bleRssi = 0;
  st.bleMtu = 0;
  st.battery = -1;
  st.ctStatus = -1;
  st.lastError[0] = '\0';
  stateUnlock();
  stateSetBleConnected(true);

  logPrintf("Bixolon SPP-R200II verbunden [%s]%s", addrText,
            g_config.mediaMode == 2 ? " - Receipt-Modus (Endlos)" : " - Label-Modus (Gap/Schwarzmarke)");

  if (!sendInitMode(g_config.mediaMode)) {
    setFailure("Bixolon: Modusbefehl fehlgeschlagen");
    handleDisconnect();
    if (initialized_) s_bt.disconnect();
    return false;
  }
  vTaskDelay(pdMS_TO_TICKS(100));
  return true;
}

bool BixolonPrinter::sendInitMode(uint8_t mediaMode) {
  const std::vector<uint8_t> cmd = labelbuddy::buildBixolonInitCommand(mediaMode);
  if (!writeAll(cmd.data(), cmd.size())) return false;
  vTaskDelay(pdMS_TO_TICKS(50));
  return true;
}

bool BixolonPrinter::ensureConnected() {
  if (isConnected()) return true;
  if (connected_) handleDisconnect();
  return connectNow();
}

bool BixolonPrinter::printBitmap(const labelbuddy::TargetConfig& cfg, uint16_t widthBytes, uint16_t rows,
                                 const uint8_t* bitmap, size_t bitmapLen) {
  if (!bitmap || widthBytes == 0 || widthBytes > labelbuddy::kBixolonPrintBytes ||
      bitmapLen != static_cast<size_t>(widthBytes) * rows) {
    return false;
  }
  if (!ensureConnected()) return false;
  if (!sendInitMode(cfg.mediaMode)) return false;

  uint32_t row = 0;
  while (row < rows) {
    const uint16_t blockRows =
        static_cast<uint16_t>(std::min<uint32_t>(labelbuddy::kBixolonMaxBlockRows, rows - row));
    const std::vector<uint8_t> header = labelbuddy::buildEscPosRasterHeader(labelbuddy::kBixolonPrintBytes, blockRows);
    if (!writeAll(header.data(), header.size())) return false;

    // Stream rows through a small stack buffer; no full-page copy is allocated.
    constexpr uint16_t kRowsPerPacket = 8;
    uint8_t packet[labelbuddy::kBixolonPrintBytes * kRowsPerPacket];
    uint16_t buffered = 0;
    for (uint16_t r = 0; r < blockRows; ++r) {
      const uint8_t* src = bitmap + static_cast<size_t>(row + r) * widthBytes;
      labelbuddy::buildEscPosRasterRow(src, widthBytes,
                                       packet + static_cast<size_t>(buffered) * labelbuddy::kBixolonPrintBytes);
      if (++buffered == kRowsPerPacket || r + 1 == blockRows) {
        const size_t bytes = static_cast<size_t>(buffered) * labelbuddy::kBixolonPrintBytes;
        if (!writeAll(packet, bytes)) return false;
        buffered = 0;
      }
    }
    row += blockRows;
  }

  const std::vector<uint8_t> footer =
      labelbuddy::buildEscPosRasterFooter(cfg.mediaMode, g_config.bixolonFeedMm);
  if (!writeAll(footer.data(), footer.size())) return false;
  if (isConnected()) s_bt.flush();
  vTaskDelay(pdMS_TO_TICKS(60));
  return true;
}

bool BixolonPrinter::beginRaster(uint16_t totalRows, uint8_t mediaMode) {
  if (totalRows == 0) return false;
  if (!ensureConnected()) return false;
  if (!sendInitMode(mediaMode)) return false;
  rasterActive_ = true;
  rasterTotalRows_ = totalRows;
  rasterRowsSent_ = 0;
  rasterBufCount_ = 0;
  rasterBlockRemaining_ = 0;

  const uint16_t block = static_cast<uint16_t>(
      std::min<uint16_t>(labelbuddy::kBixolonMaxBlockRows, totalRows));
  const std::vector<uint8_t> header =
      labelbuddy::buildEscPosRasterHeader(labelbuddy::kBixolonPrintBytes, block);
  if (!writeAll(header.data(), header.size())) {
    rasterActive_ = false;
    return false;
  }
  rasterBlockRemaining_ = block;
  return true;
}

bool BixolonPrinter::writeRasterRow(const uint8_t* srcRow, uint16_t srcWidthBytes) {
  if (!rasterActive_ || !srcRow || srcWidthBytes == 0 ||
      srcWidthBytes > labelbuddy::kBixolonPrintBytes || rasterRowsSent_ >= rasterTotalRows_) {
    return false;
  }
  labelbuddy::buildEscPosRasterRow(
      srcRow, srcWidthBytes,
      rasterBuf_ + static_cast<size_t>(rasterBufCount_) * labelbuddy::kBixolonPrintBytes);
  ++rasterBufCount_;
  ++rasterRowsSent_;
  if (rasterBlockRemaining_ > 0) --rasterBlockRemaining_;

  if (rasterBufCount_ == 8 || rasterBlockRemaining_ == 0 || rasterRowsSent_ == rasterTotalRows_) {
    const size_t bytes = static_cast<size_t>(rasterBufCount_) * labelbuddy::kBixolonPrintBytes;
    if (!writeAll(rasterBuf_, bytes)) return false;
    rasterBufCount_ = 0;
  }
  if (rasterRowsSent_ < rasterTotalRows_ && rasterBlockRemaining_ == 0) {
    const uint16_t left = static_cast<uint16_t>(rasterTotalRows_ - rasterRowsSent_);
    const uint16_t block =
        static_cast<uint16_t>(std::min<uint16_t>(labelbuddy::kBixolonMaxBlockRows, left));
    const std::vector<uint8_t> header =
        labelbuddy::buildEscPosRasterHeader(labelbuddy::kBixolonPrintBytes, block);
    if (!writeAll(header.data(), header.size())) return false;
    rasterBlockRemaining_ = block;
  }
  return true;
}

bool BixolonPrinter::endRaster(uint8_t mediaMode) {
  if (!rasterActive_) return false;
  const bool complete = (rasterRowsSent_ == rasterTotalRows_ && rasterBufCount_ == 0);
  rasterActive_ = false;
  if (!complete) return false;
  const std::vector<uint8_t> footer =
      labelbuddy::buildEscPosRasterFooter(mediaMode, g_config.bixolonFeedMm);
  const bool ok = writeAll(footer.data(), footer.size());
  if (ok && isConnected()) s_bt.flush();
  vTaskDelay(pdMS_TO_TICKS(60));
  return ok;
}

void BixolonPrinter::abortRaster() {
  rasterActive_ = false;
  rasterRowsSent_ = 0;
  rasterTotalRows_ = 0;
  rasterBlockRemaining_ = 0;
  rasterBufCount_ = 0;
}

bool BixolonPrinter::calibrateLabel() {
  if (!ensureConnected()) return false;
  const std::vector<uint8_t> cmd = labelbuddy::buildBixolonCalibrateCommand();
  const bool ok = writeAll(cmd.data(), cmd.size());
  if (ok) {
    if (isConnected()) s_bt.flush();
    logPrintf("Bixolon: Label-Kalibrierung gestartet (Drucker zieht 3 Etiketten ein)");
  }
  return ok;
}

std::vector<BixolonScanDevice> BixolonPrinter::scanDevices(int seconds) {
  std::vector<BixolonScanDevice> out;
  if (!initialized_) return out;
  if (isConnected()) {
    logPrintf("BT-Scan: trenne bestehende SPP-Verbindung");
    disconnect();
  }
  if (seconds < 2) seconds = 2;
  if (seconds > 20) seconds = 20;
  logPrintf("BT-Scan: starte Bluetooth-Inquiry (%d s)...", seconds);
  // BluetoothSerial expects milliseconds and divides by the 1280 ms inquiry unit.
  BTScanResults* results = s_bt.discover(seconds * 1280);
  logPrintf("BT-Scan: Inquiry beendet (%s)", results ? "OK" : "Fehler");
  if (!results) return out;
  const int count = results->getCount();
  for (int i = 0; i < count && out.size() < 16; ++i) {
    BTAdvertisedDevice* dev = results->getDevice(i);
    if (!dev) continue;
    BixolonScanDevice d;
    memset(&d, 0, sizeof(d));
    const std::string name = dev->getName();
    copyText(d.name, sizeof(d.name), name.c_str());
    const String addr = dev->getAddress().toString();
    copyText(d.addr, sizeof(d.addr), addr.c_str());
    d.rssi = dev->getRSSI();
    out.push_back(d);
  }
  std::sort(out.begin(), out.end(), [](const BixolonScanDevice& a, const BixolonScanDevice& b) {
    return a.rssi > b.rssi;
  });
  return out;
}

void BixolonPrinter::shutdownForOta() {
  if (released_) return;
  released_ = true;
  if (initialized_) {
    if (s_bt.hasClient() || s_bt.connected(0)) s_bt.disconnect();
    s_bt.end();
    initialized_ = false;
  }
  connected_ = false;
  stateSetBleConnected(false);
  // Return the Classic BT controller memory to the heap (only until reboot).
  esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);
  logPrintf("Bluetooth Classic fuer OTA freigegeben, Heap %u Byte", static_cast<unsigned>(ESP.getFreeHeap()));
}

#else  // !LABELBUDDY_HAS_CLASSIC_BT

#include <string.h>

namespace {

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

}  // namespace

BixolonPrinter g_bixolon;

bool BixolonPrinter::begin() {
  setFailure("Bixolon SPP-R200II (Bluetooth Classic) wird auf dieser Hardware nicht unterstuetzt");
  logPrintf("Bixolon SPP-R200II nicht verfuegbar: ESP32-S3 hat kein Bluetooth Classic");
  return false;
}

void BixolonPrinter::setFailure(const char* msg) {
  stateLock();
  RuntimeState& st = stateData();
  st.blePhase = BLE_PHASE_ERROR;
  st.bleConnected = false;
  copyText(st.lastError, sizeof(st.lastError), msg ? msg : "");
  stateUnlock();
}

bool BixolonPrinter::ensureConnected() { return false; }
void BixolonPrinter::disconnect() {
  connected_ = false;
  stateSetBleConnected(false);
  stateSetBlePhase(BLE_PHASE_IDLE);
}
bool BixolonPrinter::isConnected() { return false; }

bool BixolonPrinter::printBitmap(const labelbuddy::TargetConfig& cfg, uint16_t widthBytes, uint16_t rows,
                                 const uint8_t* bitmap, size_t bitmapLen) {
  (void)cfg;
  (void)widthBytes;
  (void)rows;
  (void)bitmap;
  (void)bitmapLen;
  return false;
}

bool BixolonPrinter::beginRaster(uint16_t totalRows, uint8_t mediaMode) {
  (void)totalRows;
  (void)mediaMode;
  return false;
}
bool BixolonPrinter::writeRasterRow(const uint8_t* srcRow, uint16_t srcWidthBytes) {
  (void)srcRow;
  (void)srcWidthBytes;
  return false;
}
bool BixolonPrinter::endRaster(uint8_t mediaMode) {
  (void)mediaMode;
  return false;
}
void BixolonPrinter::abortRaster() {}

bool BixolonPrinter::calibrateLabel() { return false; }

std::vector<BixolonScanDevice> BixolonPrinter::scanDevices(int seconds) {
  (void)seconds;
  return {};
}

void BixolonPrinter::shutdownForOta() { released_ = true; }

#endif  // LABELBUDDY_HAS_CLASSIC_BT
