#pragma once

// Build-time hardware selection. The default describes the original M5Stack
// Atom Lite; env:supermini sets LABELBUDDY_BOARD_S3=1 for an ESP32-S3 SuperMini.
#ifndef LABELBUDDY_BOARD_S3
#define LABELBUDDY_BOARD_S3 0
#endif

#if LABELBUDDY_BOARD_S3
#define LABELBUDDY_HAS_CLASSIC_BT 0
#define LABELBUDDY_BOARD_NAME "ESP32-S3 SuperMini"
#define LABELBUDDY_BOARD_SHORT "ESP32-S3 SuperMini"
#define LABELBUDDY_DEFAULT_LED_PIN 48
#define LABELBUDDY_DEFAULT_BUTTON_PIN 0
#define LABELBUDDY_OTA_MANIFEST "firmware-s3.json"
#define LABELBUDDY_OTA_FIRMWARE "firmware-s3.bin"
#else
#define LABELBUDDY_HAS_CLASSIC_BT 1
#define LABELBUDDY_BOARD_NAME "M5Stack Atom Lite"
#define LABELBUDDY_BOARD_SHORT "Atom Lite"
#define LABELBUDDY_DEFAULT_LED_PIN 27
#define LABELBUDDY_DEFAULT_BUTTON_PIN 39
#define LABELBUDDY_OTA_MANIFEST "firmware.json"
#define LABELBUDDY_OTA_FIRMWARE "firmware.bin"
#endif

// Optional build-flag overrides for board clones with different LED/button pins.
#ifndef LABELBUDDY_LED_PIN
#define LABELBUDDY_LED_PIN LABELBUDDY_DEFAULT_LED_PIN
#endif
#ifndef LABELBUDDY_BUTTON_PIN
#define LABELBUDDY_BUTTON_PIN LABELBUDDY_DEFAULT_BUTTON_PIN
#endif
