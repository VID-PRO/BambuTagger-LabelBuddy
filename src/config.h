#pragma once

#include <stddef.h>
#include <stdint.h>

#include "ql_protocol.h"

#define CTBRIDGE_VERSION "1.0.0"

struct AppConfig {
  char wifiSsid[33];
  char wifiPass[65];
  char hostname[32];
  char qlTape[12];   // Virtual Brother QL tape reported to the print client
  char btName[24];   // Substring matched against BLE device names (default "CT221B")
  char btAddr[20];   // Learned or manually entered BLE address "aa:bb:cc:dd:ee:ff" ("" = scan by name)

  uint8_t rollWidthMm;      // Physical CT221B roll width (TSPL SIZE width)
  uint8_t printWidthMm;     // Printable width 25..48 mm; bytes per BITMAP row
  uint16_t labelHeightMm;   // CT221B label length; rows = height * 8
  uint8_t gapMm;            // Gap / black mark distance
  uint8_t mediaMode;        // 0 = gap paper, 1 = black mark, 2 = continuous
  uint8_t density;          // 0..15
  uint8_t speed;            // 1..12
  bool sendMediaSetup;      // Send SIZE/GAP/DIRECTION/... (Clabel app style) or only DENSITY/SPEED/CLS
  uint8_t orientation;      // 0 = Auto (BambuTagger), 1 = 0 deg, 2 = 90 deg CW, 3 = 90 deg CCW
  uint8_t fitMode;          // 0 = contain (aspect ratio), 1 = fill/stretch the usable label area
  uint8_t marginMm;         // Safety margin on all sides in mm (0..5)
};

extern AppConfig g_config;

void configDefaults(AppConfig& cfg);
bool configValidate(const AppConfig& cfg, char* err, size_t errLen);
bool configNormalizeAddr(const char* in, char* out, size_t outLen);
ctbridge::TargetConfig configTarget(const AppConfig& cfg);

bool configLoad();
bool configSave();
void configErase();
