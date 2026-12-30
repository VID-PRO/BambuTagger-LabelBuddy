#pragma once

#include <Arduino.h>

// GitHub release OTA. Each call starts a one-shot FreeRTOS task; progress and
// results are published through RuntimeState (app_state.h).
bool otaStartCheck();
bool otaStartUpdate();
