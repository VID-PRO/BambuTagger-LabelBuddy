#include "print_server.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "app_state.h"
#include "bixolon_printer.h"
#include "config.h"
#include "test_pattern.h"

PrintServer g_printServer;

namespace {

constexpr uint32_t kIdleTimeoutMs = 60000;

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

bool isBixolonTarget() { return g_config.printerType == PRINTER_BIXOLON_SPP_R200II; }

const char* targetDisplayName() {
  return isBixolonTarget() ? "Bixolon SPP-R200II" : "CT221B";
}

bool printerIsConnected() {
  return isBixolonTarget() ? g_bixolon.isConnected() : g_ble.isConnected();
}

bool printerEnsureConnected() {
  return isBixolonTarget() ? g_bixolon.ensureConnected() : g_ble.ensureConnected();
}

void printerDisconnect() {
  if (isBixolonTarget()) {
    g_bixolon.disconnect();
  } else {
    g_ble.disconnect();
  }
}

void printerIdlePoll() {
  if (isBixolonTarget()) {
    g_bixolon.idlePoll();
  } else {
    g_ble.idlePoll();
  }
}

bool printerPrintBitmap(const labelbuddy::TargetConfig& target, uint16_t widthBytes, uint16_t rows,
                        const uint8_t* bitmap, size_t bitmapLen) {
  if (isBixolonTarget()) {
    return g_bixolon.printBitmap(target, widthBytes, rows, bitmap, bitmapLen);
  }
  return g_ble.printBitmap(target, widthBytes, rows, bitmap, bitmapLen);
}

}  // namespace

bool PrintServer::begin() {
  server_.begin(9100);
  server_.setNoDelay(true);
  logPrintf("QL-600-Emulation lauscht auf TCP-Port 9100");
  BaseType_t ok = xTaskCreatePinnedToCore(taskEntry, "qlprint", 12288, this, 4, &task_, 0);
  if (ok != pdPASS) {
    stateSetError("Druck-Task konnte nicht gestartet werden");
    return false;
  }
  return true;
}

void PrintServer::taskEntry(void* arg) {
  static_cast<PrintServer*>(arg)->taskLoop();
  vTaskDelete(nullptr);
}

void PrintServer::taskLoop() {
  for (;;) {
    const RuntimeState loopState = stateSnapshot();
    // Pause printing and release the Bluetooth link while a GitHub OTA update
    // is being checked or downloaded: the TLS stack needs the heap and the
    // flash must not be written while the printer is streaming.
    if (loopState.otaBusy) {
      if (isBixolonTarget()) {
        if (g_bixolon.isConnected()) {
          logPrintf("OTA laeuft - Bixolon-Verbindung wird voruebergehend getrennt");
          g_bixolon.disconnect();
        }
      } else if (g_ble.isConnected()) {
        logPrintf("OTA laeuft - BLE-Verbindung wird voruebergehend getrennt");
        g_ble.disconnect();
      }
      // Only signal readiness after disconnect() has fully released the link;
      // the OTA task deinitializes the Bluetooth stack right after this flag.
      otaBlePaused_ = true;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    if (loopState.btScanBusy) {
      // Web UI runs a Classic Bluetooth inquiry; keep the printer task away
      // from the SPP connection until the scan has finished.
      otaBlePaused_ = true;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    otaBlePaused_ = false;

    handleIdleRequests();

    WiFiClient c = server_.accept();
    if (c) {
      handleClient(c);
      continue;
    }

    if (printerIsConnected()) {
      printerIdlePoll();
      bleRetryDelayMs_ = 3000;
      reconnectNow_ = false;
    } else {
      const uint32_t now = millis();
      if (reconnectNow_ || now - lastBleAttemptMs_ >= bleRetryDelayMs_) {
        const bool forced = reconnectNow_;
        reconnectNow_ = false;
        lastBleAttemptMs_ = now;
        if (printerEnsureConnected()) {
          bleRetryDelayMs_ = 3000;
        } else {
          bleRetryDelayMs_ = std::min<uint32_t>(15000, bleRetryDelayMs_ + 2000);
          if (forced) bleRetryDelayMs_ = 3000;
        }
      }
    }

    tryTestPrint();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void PrintServer::handleIdleRequests() {
  RuntimeState s = stateSnapshot();
  if (s.bixolonCalibrateRequested) {
    stateLock();
    stateData().bixolonCalibrateRequested = false;
    stateUnlock();
    if (isBixolonTarget()) {
      if (!printerIsConnected()) {
        logPrintf("Bixolon-Kalibrierung nicht moeglich: Drucker nicht verbunden");
      } else if (!g_bixolon.calibrateLabel()) {
        stateSetError("Bixolon-Kalibrierung konnte nicht gesendet werden");
      }
    }
  }
  if (!s.reconnectRequested && !s.forgetRequested) return;

  const bool forget = s.forgetRequested;
  stateLock();
  stateData().reconnectRequested = false;
  stateData().forgetRequested = false;
  stateUnlock();

  if (forget) {
    if (isBixolonTarget()) {
      if (g_config.bixolonAddr[0] != '\0') {
        g_config.bixolonAddr[0] = '\0';
        configSave();
      }
      logPrintf("Gespeicherte Bixolon-Adresse geloescht");
    } else {
      if (g_config.btAddr[0] != '\0') {
        g_config.btAddr[0] = '\0';
        configSave();
      }
      logPrintf("Gespeicherte BLE-Adresse geloescht, suche CT221B erneut");
    }
  } else {
    logPrintf("%s-Verbindung wird auf Wunsch neu aufgebaut", targetDisplayName());
  }
  printerDisconnect();
  lastBleAttemptMs_ = 0;
  bleRetryDelayMs_ = 3000;
  reconnectNow_ = true;
}

void PrintServer::mappedErrors(bool& disconnected, uint8_t& err1, uint8_t& err2) {
  const RuntimeState s = stateSnapshot();
  disconnected = !s.bleConnected;
  err1 = 0;
  err2 = 0;
  if (!s.bleConnected) {
    err1 |= labelbuddy::kQlError1PrinterOff;
    err2 |= labelbuddy::kQlError2CommError;
    return;
  }
  switch (s.ctStatus) {
    case 0x04:
      err1 |= labelbuddy::kQlError1NoMedia;
      break;
    case 0x05:
      err2 |= labelbuddy::kQlError2CoverOpen;
      break;
    case 0x01:
      err2 |= labelbuddy::kQlError2System;
      break;
    default:
      break;
  }
}

void PrintServer::sendStatus(uint8_t statusType, uint8_t extraErr1, uint8_t extraErr2) {
  if (!client_.connected()) return;
  const labelbuddy::TapeSpec* tape = labelbuddy::findTapeSpec(g_config.qlTape);
  if (!tape) return;
  bool disconnected = false;
  uint8_t err1 = 0, err2 = 0;
  mappedErrors(disconnected, err1, err2);
  err1 |= extraErr1;
  err2 |= extraErr2;
  uint8_t block[32];
  labelbuddy::buildQlStatus(block, *tape, statusType, err1, err2);
  const size_t n = client_.write(block, sizeof(block));
  if (n != sizeof(block)) {
    logPrintf("Warnung: QL-Status konnte nicht vollstaendig gesendet werden (%u/%u)", static_cast<unsigned>(n),
              static_cast<unsigned>(sizeof(block)));
  }
}

void PrintServer::handleClient(WiFiClient c) {
  client_ = c;
  parser_.reset();
  jobCounted_ = false;
  pageOk_ = true;
  pageError_[0] = '\0';

  const String ip = c.remoteIP().toString();
  stateLock();
  stateData().clientConnected = true;
  copyText(stateData().clientIp, sizeof(stateData().clientIp), ip.c_str());
  stateUnlock();
  logPrintf("QL-Verbindung von %s", ip.c_str());

  uint32_t lastActivity = millis();
  uint8_t buf[512];
  while (client_.connected()) {
    const int avail = client_.available();
    if (avail > 0) {
      const int want = std::min<int>(avail, sizeof(buf));
      const int n = client_.read(buf, want);
      if (n > 0) {
        lastActivity = millis();
        parser_.feed(buf, static_cast<size_t>(n));
      }
    } else {
      if (millis() - lastActivity > kIdleTimeoutMs) {
        logPrintf("QL-Verbindung von %s: Zeitlimit ohne Daten erreicht", ip.c_str());
        break;
      }
      vTaskDelay(pdMS_TO_TICKS(2));
    }
  }

  client_.stop();
  stateLock();
  stateData().clientConnected = false;
  stateData().clientIp[0] = '\0';
  stateUnlock();
  logPrintf("QL-Verbindung von %s beendet", ip.c_str());
}

void PrintServer::onInitialize() {
  converter_.setTarget(configTarget(g_config));
  pageOk_ = true;
}

void PrintServer::onMode(uint8_t mode) {
  (void)mode;
}

void PrintServer::onStatusRequest() {
  sendStatus(labelbuddy::kQlStatusReply);
  bool disconnected = false;
  uint8_t err1 = 0, err2 = 0;
  mappedErrors(disconnected, err1, err2);
  if (err1 || err2) {
    logPrintf("QL-Status abgefragt: Band %s, Fehler 0x%02X/0x%02X", g_config.qlTape, err1, err2);
  } else {
    logPrintf("QL-Status abgefragt: Band %s, bereit", g_config.qlTape);
  }
}

void PrintServer::onPageBegin(const labelbuddy::QLPageHeader& h) {
  tape_ = labelbuddy::findTapeSpec(g_config.qlTape);
  if (!tape_) {
    pageOk_ = false;
    copyText(pageError_, sizeof(pageError_), "Virtuelles QL-Band ungueltig");
    return;
  }
  const labelbuddy::TargetConfig target = configTarget(g_config);
  converter_.setTarget(target);

  // Bixolon: for 0-degree pages stream rows straight to the ESC/POS raster
  // stream instead of allocating the full 9.6 kB label bitmap.
  streamingBixolon_ = isBixolonTarget() && !labelbuddy::willRotate(target, *tape_, h.rasterLines);
  rasterStarted_ = false;
  streamRows_ = target.outHeightRows();
  converter_.setRowSink(streamingBixolon_ ? this : nullptr);

  std::string err;
  pageOk_ = converter_.beginPage(*tape_, h.rasterLines, h.highRes, &err);
  pageError_[0] = '\0';
  if (!pageOk_) {
    if (streamingBixolon_ && rasterStarted_) g_bixolon.abortRaster();
    streamingBixolon_ = false;
    rasterStarted_ = false;
    converter_.setRowSink(nullptr);
    copyText(pageError_, sizeof(pageError_), err.empty() ? "Seite konnte nicht vorbereitet werden" : err.c_str());
    logPrintf("QL-Seite abgelehnt: %s", pageError_);
    return;
  }

  if ((h.validFlags & 0x02) && h.mediaType != tape_->mediaType) {
    logPrintf("Hinweis: QL-Medienart 0x%02X weicht vom virtuellen Band %s (0x%02X) ab", h.mediaType, tape_->id,
              tape_->mediaType);
  }
  if ((h.validFlags & 0x04) && h.mediaWidthMm != tape_->widthMm) {
    logPrintf("Hinweis: QL-Breite %u mm weicht vom virtuellen Band %s (%u mm) ab", h.mediaWidthMm, tape_->id,
              tape_->widthMm);
  }
  if ((h.validFlags & 0x08) && tape_->lengthMm && h.mediaLengthMm != tape_->lengthMm) {
    logPrintf("Hinweis: QL-Laenge %u mm weicht vom virtuellen Band %s (%u mm) ab", h.mediaLengthMm, tape_->id,
              tape_->lengthMm);
  }
}

void PrintServer::onRasterLine(const uint8_t line[90]) {
  if (pageOk_) converter_.addLine(line);
}

void PrintServer::onZeroLine() {
  if (pageOk_) converter_.addZeroLine();
}

bool PrintServer::emitRow(const uint8_t* row, uint16_t widthBytes) {
  if (!streamingBixolon_) return false;
  if (!rasterStarted_) {
    if (!g_bixolon.beginRaster(streamRows_, g_config.mediaMode)) return false;
    rasterStarted_ = true;
  }
  return g_bixolon.writeRasterRow(row, widthBytes);
}

void PrintServer::onPageEnd(bool finalPage) {
  (void)finalPage;
  if (!pageOk_) {
    if (streamingBixolon_ && rasterStarted_) g_bixolon.abortRaster();
    streamingBixolon_ = false;
    rasterStarted_ = false;
    converter_.setRowSink(nullptr);
    stateSetError(pageError_[0] ? pageError_ : "QL-Seite konnte nicht verarbeitet werden");
    sendStatus(labelbuddy::kQlStatusError, 0, labelbuddy::kQlError2System);
    pageOk_ = true;
    pageError_[0] = '\0';
    return;
  }

  const labelbuddy::ConvertStats stats = converter_.finishPage();
  if (!stats.ok) {
    if (streamingBixolon_ && rasterStarted_) g_bixolon.abortRaster();
    streamingBixolon_ = false;
    rasterStarted_ = false;
    converter_.setRowSink(nullptr);
    stateSetError(stats.error ? stats.error : "QL-Seite konnte nicht umgewandelt werden");
    sendStatus(labelbuddy::kQlStatusError, 0, labelbuddy::kQlError2System);
    converter_.releaseBuffers();
    pageOk_ = true;
    return;
  }

  if (stats.receivedRows != stats.declaredRows) {
    logPrintf("Warnung: QL-Seite unvollstaendig empfangen (%u von %u Zeilen)", stats.receivedRows, stats.declaredRows);
  }

  const labelbuddy::TargetConfig target = converter_.target();
  logPrintf("Druck: QL %s, %u Zeilen -> %s %ux%u mm, Inhalt %ux%u dots bei (%u,%u), Faktor %.2f%s", tape_->id,
            stats.declaredRows, targetDisplayName(), target.printWidthMm, target.labelHeightMm, stats.contentWidth,
            stats.contentHeight, stats.offsetX, stats.offsetY, stats.scale,
            streamingBixolon_ ? " (Streaming)" : "");

  bool ok = false;
  if (streamingBixolon_) {
    ok = g_bixolon.endRaster(target.mediaMode);
  } else {
    if (!printerIsConnected()) {
      logPrintf("%s nicht verbunden, versuche Verbindung aufzubauen...", targetDisplayName());
      printerEnsureConnected();
    }
    if (!printerIsConnected()) {
      char msg[96];
      snprintf(msg, sizeof(msg), "%s nicht verbunden - Druckauftrag verworfen", targetDisplayName());
      stateSetError(msg);
      sendStatus(labelbuddy::kQlStatusError, 0, labelbuddy::kQlError2CommError);
      converter_.setRowSink(nullptr);
      converter_.releaseBuffers();
      pageOk_ = true;
      return;
    }
    ok = printerPrintBitmap(target, converter_.widthBytes(), converter_.rows(), converter_.bitmap().data(),
                            converter_.bitmap().size());
  }
  const bool wasStreaming = streamingBixolon_;
  streamingBixolon_ = false;
  rasterStarted_ = false;
  converter_.setRowSink(nullptr);
  if (!ok) {
    char msg[120];
    snprintf(msg, sizeof(msg), "Uebertragung an den %s fehlgeschlagen", targetDisplayName());
    (void)wasStreaming;
    stateSetError(msg);
    sendStatus(labelbuddy::kQlStatusError, 0, labelbuddy::kQlError2CommError);
    converter_.releaseBuffers();
    pageOk_ = true;
    return;
  }

  stateLock();
  RuntimeState& st = stateData();
  ++st.pages;
  if (!jobCounted_) {
    ++st.jobs;
    jobCounted_ = true;
  }
  st.lastPrintMs = millis();
  st.lastOutWidth = target.printWidthMm;
  st.lastOutRows = target.outHeightRows();
  st.lastContentW = stats.contentWidth;
  st.lastContentH = stats.contentHeight;
  st.lastOffsetX = stats.offsetX;
  st.lastOffsetY = stats.offsetY;
  st.lastScale = stats.scale;
  st.lastSrcRows = stats.receivedRows;
  copyText(st.lastTape, sizeof(st.lastTape), tape_->id);
  st.lastError[0] = '\0';
  stateUnlock();

  converter_.releaseBuffers();
  sendStatus(labelbuddy::kQlStatusCompleted);
  pageOk_ = true;
  pageError_[0] = '\0';
}

void PrintServer::setTestResult(bool ok, const char* msg) {
  stateLock();
  stateData().testBusy = false;
  stateData().testOk = ok;
  copyText(stateData().testMessage, sizeof(stateData().testMessage), msg);
  stateUnlock();
}

void PrintServer::tryTestPrint() {
  const RuntimeState s = stateSnapshot();
  if (!s.testRequested) return;

  stateLock();
  stateData().testRequested = false;
  stateData().testBusy = true;
  stateData().testMessage[0] = '\0';
  stateUnlock();

  logPrintf("Testdruck angefordert");
  if (!printerIsConnected()) {
    const RuntimeState cur = stateSnapshot();
    char msg[128];
    snprintf(msg, sizeof(msg), "%s nicht verbunden%s%s", targetDisplayName(), cur.lastError[0] ? ": " : "",
             cur.lastError);
    setTestResult(false, msg);
    logPrintf("Testdruck nicht moeglich: %s", msg);
    return;
  }

  const labelbuddy::TargetConfig target = configTarget(g_config);
  std::vector<uint8_t> bitmap;
  buildTestPattern(target, bitmap);
  const uint16_t wb = target.printWidthMm;
  const uint16_t rows = target.outHeightRows();
  const bool ok = printerPrintBitmap(target, wb, rows, bitmap.data(), bitmap.size());
  char msg[128];
  if (ok) {
    snprintf(msg, sizeof(msg), "Testetikett %ux%u mm an %s gesendet", target.printWidthMm, target.labelHeightMm,
             targetDisplayName());
    logPrintf("%s", msg);
    stateLock();
    RuntimeState& st = stateData();
    st.lastPrintMs = millis();
    st.lastOutWidth = wb;
    st.lastOutRows = rows;
    st.lastContentW = target.outWidthDots();
    st.lastContentH = rows;
    st.lastOffsetX = 0;
    st.lastOffsetY = 0;
    st.lastScale = 1.0f;
    copyText(st.lastTape, sizeof(st.lastTape), "Test");
    st.lastError[0] = '\0';
    stateUnlock();
    setTestResult(true, msg);
  } else {
    snprintf(msg, sizeof(msg), "Testdruck fehlgeschlagen (%s-Uebertragung)", targetDisplayName());
    setTestResult(false, msg);
    stateSetError(msg);
  }
}
