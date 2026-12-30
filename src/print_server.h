#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiServer.h>

#include "ble_printer.h"
#include "ql_protocol.h"

// TCP port 9100 server that emulates a Brother QL-600 and forwards each page
// to the CT221B over BLE. Runs in its own FreeRTOS task because BLE transfers
// and printing block for several seconds.
class PrintServer : public labelbuddy::QLHandler, public labelbuddy::QLRowSink {
 public:
  bool begin();

  // True while the print task has disconnected BLE and is parked for an OTA
  // job. The OTA task waits for this before touching/deinitializing NimBLE.
  bool otaBlePaused() const { return otaBlePaused_; }

  // labelbuddy::QLHandler
  void onInitialize() override;
  void onMode(uint8_t mode) override;
  void onStatusRequest() override;
  void onPageBegin(const labelbuddy::QLPageHeader& header) override;
  void onRasterLine(const uint8_t line[90]) override;
  void onZeroLine() override;
  void onPageEnd(bool finalPage) override;

  // labelbuddy::QLRowSink (streaming Bixolon rows for 0-degree pages)
  bool emitRow(const uint8_t* row, uint16_t widthBytes) override;

 private:
  static void taskEntry(void* arg);
  void taskLoop();
  void handleClient(WiFiClient c);
  void sendStatus(uint8_t statusType, uint8_t extraErr1 = 0, uint8_t extraErr2 = 0);
  void mappedErrors(bool& disconnected, uint8_t& err1, uint8_t& err2);
  void handleIdleRequests();
  void tryTestPrint();
  void setTestResult(bool ok, const char* msg);

  WiFiServer server_{9100, 4};
  WiFiClient client_;
  labelbuddy::QLStreamParser parser_{*this};
  labelbuddy::QLPageConverter converter_;
  const labelbuddy::TapeSpec* tape_ = nullptr;
  bool pageOk_ = false;
  char pageError_[96] = {0};
  bool jobCounted_ = false;
  uint32_t lastBleAttemptMs_ = 0;
  uint32_t bleRetryDelayMs_ = 2000;
  bool reconnectNow_ = true;
  volatile bool otaBlePaused_ = false;
  bool streamingBixolon_ = false;
  bool rasterStarted_ = false;
  uint16_t streamRows_ = 0;
  TaskHandle_t task_ = nullptr;
};

extern PrintServer g_printServer;
