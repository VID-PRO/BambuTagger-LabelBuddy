#pragma once

#include <Arduino.h>

#include <vector>

#include "app_state.h"
#include "config.h"

struct BixolonScanDevice {
  char name[32];
  char addr[18];
  int rssi;
};

// Bixolon SPP-R200II backend: Bluetooth Classic SPP (ESP32 Bluedroid master)
// and ESC/POS raster printing (GS v 0). Only one of BlePrinter (NimBLE) and
// BixolonPrinter (Bluedroid Classic) is initialized per boot. On ESP32-S3
// boards (no Bluetooth Classic) the backend is compiled to safe no-op stubs.
class BixolonPrinter {
 public:
  bool begin();
  bool ensureConnected();
  void disconnect();
  bool isConnected();
  void idlePoll() {}

  // Sends the QL page as an ESC/POS raster bit image (centred in 384 dots).
  bool printBitmap(const labelbuddy::TargetConfig& cfg, uint16_t widthBytes, uint16_t rows,
                   const uint8_t* bitmap, size_t bitmapLen);

  // Streaming variant for non-rotated pages: starts the GS v 0 header, accepts
  // one 1-bpp row at a time (0 = black, 1 = white, widthBytes bytes) and sends
  // the footer at the end. Avoids buffering the full label bitmap in RAM.
  bool beginRaster(uint16_t totalRows, uint8_t mediaMode);
  bool writeRasterRow(const uint8_t* srcRow, uint16_t srcWidthBytes);
  bool endRaster(uint8_t mediaMode);
  void abortRaster();

  // BS L L + BS L A: enter label mode and auto-calibrate (feeds 3 labels).
  bool calibrateLabel();

  // Classic Bluetooth inquiry; used by the web UI to find the printer address.
  std::vector<BixolonScanDevice> scanDevices(int seconds = 6);

  // Closes SPP/Bluedroid and releases the BT controller memory before OTA.
  // Bluetooth stays off until the next reboot.
  void shutdownForOta();

 private:
  bool connectNow();
  bool sendInitMode(uint8_t mediaMode);
  bool writeAll(const uint8_t* data, size_t len);
  void setFailure(const char* msg);
  void handleDisconnect();

  bool initialized_ = false;
  bool connected_ = false;
  bool released_ = false;

  bool rasterActive_ = false;
  uint16_t rasterTotalRows_ = 0;
  uint16_t rasterRowsSent_ = 0;
  uint16_t rasterBlockRemaining_ = 0;
  uint8_t rasterBufCount_ = 0;
  uint8_t rasterBuf_[48 * 8] = {0};
};

extern BixolonPrinter g_bixolon;
