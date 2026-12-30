#include "app_state.h"

#include "version.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {

SemaphoreHandle_t s_stateMutex = nullptr;
RuntimeState s_state;

// Persists the last OTA check result across the short reboot that Bixolon mode
// needs to restore Bluetooth Classic after a memory-heavy HTTPS check.
struct OtaPersistData {
  uint32_t magic;
  uint8_t checked;
  uint8_t available;
  char installed[32];
  char latest[32];
  char releaseUrl[192];
  char status[160];
};
constexpr uint32_t kOtaPersistMagic = 0x4C424F54UL;  // "LBOT"
RTC_NOINIT_ATTR OtaPersistData s_otaPersist;

constexpr size_t kLogSize = 2048;
char s_logRing[kLogSize];
size_t s_logHead = 0;
size_t s_logLen = 0;
portMUX_TYPE s_logMux = portMUX_INITIALIZER_UNLOCKED;

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

}  // namespace

void stateOtaRestorePersist() {
  if (s_otaPersist.magic != kOtaPersistMagic) return;
  const bool sameVersion = strcmp(s_otaPersist.installed, LABELBUDDY_VERSION) == 0;
  if (sameVersion) {
    RuntimeState& st = s_state;
    st.otaChecked = s_otaPersist.checked != 0;
    st.otaUpdateAvailable = s_otaPersist.available != 0;
    copyText(st.otaLatestVersion, sizeof(st.otaLatestVersion), s_otaPersist.latest);
    copyText(st.otaReleaseUrl, sizeof(st.otaReleaseUrl), s_otaPersist.releaseUrl);
    copyText(st.otaStatus, sizeof(st.otaStatus), s_otaPersist.status);
    char* suffix = strstr(st.otaStatus, " - Neustart...");
    if (suffix) *suffix = '\0';
    if (st.otaUpdateAvailable && strcmp(st.otaLatestVersion, LABELBUDDY_VERSION) == 0) {
      st.otaUpdateAvailable = false;
      snprintf(st.otaStatus, sizeof(st.otaStatus), "Firmware ist aktuell (v%s)", LABELBUDDY_VERSION);
    }
  }
  s_otaPersist.magic = 0;
}

void stateInit() {
  if (!s_stateMutex) s_stateMutex = xSemaphoreCreateMutex();
  s_state = RuntimeState{};
  s_logHead = 0;
  s_logLen = 0;
  memset(s_logRing, 0, sizeof(s_logRing));
  stateOtaRestorePersist();
}

void stateOtaSavePersist() {
  stateLock();
  const RuntimeState& st = s_state;
  s_otaPersist.magic = kOtaPersistMagic;
  s_otaPersist.checked = st.otaChecked ? 1 : 0;
  s_otaPersist.available = st.otaUpdateAvailable ? 1 : 0;
  copyText(s_otaPersist.installed, sizeof(s_otaPersist.installed), LABELBUDDY_VERSION);
  copyText(s_otaPersist.latest, sizeof(s_otaPersist.latest), st.otaLatestVersion);
  copyText(s_otaPersist.releaseUrl, sizeof(s_otaPersist.releaseUrl), st.otaReleaseUrl);
  copyText(s_otaPersist.status, sizeof(s_otaPersist.status), st.otaStatus);
  stateUnlock();
}

void stateLock() {
  if (s_stateMutex) xSemaphoreTake(s_stateMutex, portMAX_DELAY);
}

void stateUnlock() {
  if (s_stateMutex) xSemaphoreGive(s_stateMutex);
}

RuntimeState& stateData() { return s_state; }

RuntimeState stateSnapshot() {
  stateLock();
  RuntimeState copy = s_state;
  stateUnlock();
  return copy;
}

void stateSetBlePhase(uint8_t phase) {
  stateLock();
  s_state.blePhase = phase;
  if (phase != BLE_PHASE_CONNECTED) s_state.bleConnected = false;
  stateUnlock();
}

void stateSetBleConnected(bool connected) {
  stateLock();
  s_state.bleConnected = connected;
  if (connected) {
    s_state.blePhase = BLE_PHASE_CONNECTED;
    ++s_state.bleConnects;
  } else {
    if (s_state.blePhase == BLE_PHASE_CONNECTED) s_state.blePhase = BLE_PHASE_IDLE;
    s_state.bleMtu = 0;
    s_state.battery = -1;
    s_state.ctStatus = -1;
    ++s_state.bleDisconnects;
  }
  stateUnlock();
}

void stateSetError(const char* msg) {
  stateLock();
  copyText(s_state.lastError, sizeof(s_state.lastError), msg);
  ++s_state.errors;
  stateUnlock();
  logPrintf("FEHLER: %s", msg ? msg : "");
}

void stateSetInfo(const char* fmt, ...) {
  char buf[192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  stateLock();
  copyText(s_state.lastInfo, sizeof(s_state.lastInfo), buf);
  stateUnlock();
}

void logPrintf(const char* fmt, ...) {
  char msg[224];
  va_list ap;
  va_start(ap, fmt);
  const int n = vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);
  if (n <= 0) return;

  char line[256];
  const unsigned long ms = millis();
  const int len = snprintf(line, sizeof(line), "[%6lu.%03lu] %s\n", ms / 1000UL, ms % 1000UL, msg);
  if (len <= 0) return;
  const size_t total = static_cast<size_t>(len) < sizeof(line) ? static_cast<size_t>(len) : sizeof(line) - 1;

  Serial.print(line);

  portENTER_CRITICAL(&s_logMux);
  for (size_t i = 0; i < total; ++i) {
    s_logRing[s_logHead] = line[i];
    s_logHead = (s_logHead + 1) % kLogSize;
    if (s_logLen < kLogSize) ++s_logLen;
  }
  portEXIT_CRITICAL(&s_logMux);
}

void logCopy(char* out, size_t maxLen) {
  if (!out || maxLen == 0) return;
  if (maxLen == 1) {
    out[0] = '\0';
    return;
  }
  portENTER_CRITICAL(&s_logMux);
  size_t n = s_logLen;
  if (n > maxLen - 1) {
    // Keep the newest tail of the ring.
    n = maxLen - 1;
  }
  const size_t start = (s_logHead + kLogSize - (s_logLen < n ? s_logLen : n)) % kLogSize;
  for (size_t i = 0; i < n; ++i) out[i] = s_logRing[(start + i) % kLogSize];
  out[n] = '\0';
  portEXIT_CRITICAL(&s_logMux);
}
