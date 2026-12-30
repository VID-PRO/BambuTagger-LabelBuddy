#pragma once

#include <Arduino.h>

void networkBegin();
void networkLoop();

bool networkStaConnected();
bool networkApActive();
IPAddress networkStaIp();
IPAddress networkApIp();
const char* networkHostname();
const char* networkApSsid();
const char* networkApPass();
