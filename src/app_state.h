#pragma once

#include <Arduino.h>

enum BlePhase : uint8_t {
  BLE_PHASE_IDLE = 0,        // initialising / waiting
  BLE_PHASE_SCANNING = 1,
  BLE_PHASE_CONNECTING = 2,
  BLE_PHASE_CONNECTED = 3,
  BLE_PHASE_ERROR = 4,
};

struct RuntimeState {
  uint8_t blePhase = BLE_PHASE_IDLE;
  bool bleConnected = false;
  char bleDevice[40] = {0};
  char bleAddr[20] = {0};
  int bleRssi = 0;
  uint16_t bleMtu = 0;
  int battery = -1;
  int ctStatus = -1;  // last CT221B status byte (0x20 ready, 0x04 no paper, 0x05 cover open)
  uint32_t bleConnects = 0;
  uint32_t bleDisconnects = 0;

  bool clientConnected = false;
  char clientIp[24] = {0};
  uint32_t jobs = 0;
  uint32_t pages = 0;
  uint32_t errors = 0;
  char lastError[160] = {0};
  char lastInfo[192] = {0};
  uint32_t lastPrintMs = 0;
  uint16_t lastOutWidth = 0;
  uint16_t lastOutRows = 0;
  uint16_t lastContentW = 0;
  uint16_t lastContentH = 0;
  uint16_t lastOffsetX = 0;
  uint16_t lastOffsetY = 0;
  float lastScale = 0.0f;
  uint32_t lastSrcRows = 0;
  char lastTape[12] = {0};

  bool testRequested = false;
  bool testBusy = false;
  bool testOk = false;
  char testMessage[128] = {0};

  bool reconnectRequested = false;
  bool forgetRequested = false;
  bool rebootRequested = false;
  bool bixolonCalibrateRequested = false;
  bool btScanBusy = false;

  // GitHub firmware update (OTA)
  bool otaBusy = false;
  uint8_t otaPercent = 0;
  bool otaChecked = false;
  bool otaUpdateAvailable = false;
  char otaStatus[160] = {0};
  char otaLatestVersion[32] = {0};
  char otaReleaseUrl[192] = {0};
};

void stateInit();
void stateLock();
void stateUnlock();
RuntimeState& stateData();
RuntimeState stateSnapshot();
void stateSetBlePhase(uint8_t phase);
void stateSetBleConnected(bool connected);
void stateSetError(const char* msg);
void stateSetInfo(const char* fmt, ...);
void stateOtaSavePersist();

// ---------------------------------------------------------------- log ring
void logPrintf(const char* fmt, ...);
void logCopy(char* out, size_t maxLen);  // always NUL terminated
