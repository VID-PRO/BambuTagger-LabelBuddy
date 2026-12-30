#include "ota.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ctype.h>
#include <mbedtls/sha256.h>
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "ble_printer.h"
#include "config.h"
#include "network.h"

namespace {

constexpr const char* kApiLatest = "https://api.github.com/repos/VID-PRO/BambuTagger-LabelBuddy/releases/latest";
constexpr const char* kUserAgent = "BambuTagger-LabelBuddy/" LABELBUDDY_VERSION;
// The min_spiffs partition table provides 0x1E0000 byte app slots.
constexpr size_t kMaxFirmwareSize = 0x1D0000;
constexpr uint32_t kOtaTaskStack = 14336;
constexpr uint32_t kStallTimeoutMs = 30000;

enum OtaJob : uintptr_t {
  OTA_JOB_CHECK = 1,
  OTA_JOB_UPDATE = 2,
};

char s_latestVersion[32] = {0};
char s_sha256[65] = {0};
char s_assetUrl[320] = {0};
char s_releaseUrl[192] = {0};
size_t s_firmwareSize = 0;

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

void setProgress(int percent, const char* status) {
  stateLock();
  if (percent >= 0) {
    if (percent > 100) percent = 100;
    stateData().otaPercent = static_cast<uint8_t>(percent);
  }
  if (status) copyText(stateData().otaStatus, sizeof(stateData().otaStatus), status);
  stateUnlock();
}

bool validVersion(const char* v) {
  if (!v) return false;
  const size_t n = strlen(v);
  if (n == 0 || n > 31) return false;
  for (size_t i = 0; i < n; ++i) {
    const unsigned char c = static_cast<unsigned char>(v[i]);
    if (!isalnum(c) && c != '.' && c != '-' && c != '_' && c != '+') return false;
  }
  return true;
}

bool validSha256(const char* s) {
  if (!s || strlen(s) != 64) return false;
  for (int i = 0; i < 64; ++i) {
    if (!isxdigit(static_cast<unsigned char>(s[i]))) return false;
  }
  return true;
}

void lowerCopy(char* dst, size_t dstSize, const char* src) {
  size_t i = 0;
  if (dstSize == 0) return;
  for (; src && src[i] && i + 1 < dstSize; ++i) dst[i] = static_cast<char>(tolower(static_cast<unsigned char>(src[i])));
  dst[i] = '\0';
}

void setError(char* err, size_t errLen, const char* msg) {
  if (err && errLen) copyText(err, errLen, msg);
}

bool fetchText(const char* url, String& out, char* err, size_t errLen) {
  bool ok = false;
  {
    WiFiClientSecure client;
    client.setInsecure();  // Integrity is verified via the SHA-256 manifest below.
    HTTPClient http;
    http.setTimeout(20000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setRedirectLimit(5);
    http.setUserAgent(kUserAgent);
    http.addHeader("Accept", "application/octet-stream, application/json");
    if (!http.begin(client, url)) {
      setError(err, errLen, "HTTPS-Verbindung konnte nicht gestartet werden");
      return false;
    }
    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
      char msg[96];
      snprintf(msg, sizeof(msg), "Download fehlgeschlagen (HTTP %d)", code);
      setError(err, errLen, msg);
    } else if (http.getSize() > 65536) {
      setError(err, errLen, "Serverantwort ist unerwartet gross");
    } else {
      out = http.getString();
      ok = out.length() > 0;
      if (!ok) setError(err, errLen, "Serverantwort ist leer");
    }
    http.end();
  }
  return ok;
}

// Reads the latest GitHub release and its firmware.json manifest into the
// s_* globals. Keeps the large JSON document scoped so its memory is free
// before the firmware download starts.
bool fetchLatest(char* err, size_t errLen) {
  String manifestUrl;
  String firmwareUrl;
  String manifestText;
  char tag[40] = {0};
  char apiReleaseUrl[192] = {0};

  {
    setProgress(-1, "Frage GitHub nach dem neuesten Release ab...");
    WiFiClientSecure client;
    client.setInsecure();  // Manifest SHA-256 is the integrity anchor (TLS best effort).
    HTTPClient http;
    http.setTimeout(20000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setRedirectLimit(5);
    http.setUserAgent(kUserAgent);
    http.addHeader("Accept", "application/vnd.github+json");
    if (!http.begin(client, kApiLatest)) {
      setError(err, errLen, "GitHub-API konnte nicht verbunden werden");
      return false;
    }
    const int code = http.GET();
    if (code == 404) {
      http.end();
      setError(err, errLen, "Noch kein GitHub-Release vorhanden");
      return false;
    }
    if (code != HTTP_CODE_OK) {
      char msg[96];
      snprintf(msg, sizeof(msg), "GitHub-API antwortet mit HTTP %d", code);
      http.end();
      setError(err, errLen, msg);
      return false;
    }

    DynamicJsonDocument filter(1024);
    filter["tag_name"] = true;
    filter["html_url"] = true;
    filter["assets"][0]["name"] = true;
    filter["assets"][0]["browser_download_url"] = true;
    DynamicJsonDocument doc(6144);
    const DeserializationError je = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    http.end();
    if (je) {
      setError(err, errLen, "GitHub-Release konnte nicht gelesen werden");
      return false;
    }
    copyText(tag, sizeof(tag), doc["tag_name"] | "");
    copyText(apiReleaseUrl, sizeof(apiReleaseUrl), doc["html_url"] | "");
    JsonArray assets = doc["assets"].as<JsonArray>();
    for (JsonObject a : assets) {
      const char* name = a["name"] | "";
      const char* url = a["browser_download_url"] | "";
      if (strcmp(name, "firmware.json") == 0) manifestUrl = url;
      if (strcmp(name, "firmware.bin") == 0) firmwareUrl = url;
    }
  }

  if (manifestUrl.length() == 0) {
    setError(err, errLen, "Release enthaelt keine firmware.json (bitte Release-Workflow neu ausfuehren)");
    return false;
  }
  if (firmwareUrl.length() == 0) {
    setError(err, errLen, "Release enthaelt keine firmware.bin");
    return false;
  }
  if (!fetchText(manifestUrl.c_str(), manifestText, err, errLen)) return false;

  {
    DynamicJsonDocument m(1024);
    const DeserializationError je = deserializeJson(m, manifestText);
    if (je) {
      setError(err, errLen, "firmware.json ist ungueltig");
      return false;
    }
    const char* ver = m["version"] | "";
    const char* sha = m["sha256"] | "";
    size_t size = m["size"] | 0;
    const char* file = m["file"] | "firmware.bin";
    if (!validVersion(ver)) {
      setError(err, errLen, "firmware.json enthaelt keine gueltige Version");
      return false;
    }
    if (!validSha256(sha)) {
      setError(err, errLen, "firmware.json enthaelt keine gueltige SHA-256-Pruefsumme");
      return false;
    }
    if (size < 65536 || size > kMaxFirmwareSize) {
      setError(err, errLen, "Firmwaregroesse in firmware.json ist unplausibel");
      return false;
    }
    if (strcmp(file, "firmware.bin") != 0) {
      setError(err, errLen, "firmware.json verweist auf eine unbekannte Datei");
      return false;
    }
    copyText(s_latestVersion, sizeof(s_latestVersion), ver);
    lowerCopy(s_sha256, sizeof(s_sha256), sha);
    s_firmwareSize = size;
  }

  copyText(s_assetUrl, sizeof(s_assetUrl), firmwareUrl.c_str());
  if (tag[0] == '\0' && apiReleaseUrl[0] == '\0') {
    setError(err, errLen, "Release-Informationen unvollstaendig");
    return false;
  }
  if (apiReleaseUrl[0]) {
    copyText(s_releaseUrl, sizeof(s_releaseUrl), apiReleaseUrl);
  } else {
    snprintf(s_releaseUrl, sizeof(s_releaseUrl), "https://github.com/VID-PRO/BambuTagger-LabelBuddy/releases/tag/%s", tag);
  }
  return true;
}

bool runCheck(char* err, size_t errLen) {
  if (!fetchLatest(err, errLen)) return false;
  const bool available = strcmp(s_latestVersion, LABELBUDDY_VERSION) != 0;
  char status[160];
  if (available) {
    snprintf(status, sizeof(status), "Update verfuegbar: v%s (installiert: v%s)", s_latestVersion, LABELBUDDY_VERSION);
  } else {
    snprintf(status, sizeof(status), "Firmware ist aktuell (v%s)", LABELBUDDY_VERSION);
  }
  stateLock();
  RuntimeState& st = stateData();
  st.otaChecked = true;
  st.otaUpdateAvailable = available;
  st.otaPercent = 0;
  copyText(st.otaLatestVersion, sizeof(st.otaLatestVersion), s_latestVersion);
  copyText(st.otaReleaseUrl, sizeof(st.otaReleaseUrl), s_releaseUrl);
  copyText(st.otaStatus, sizeof(st.otaStatus), status);
  stateUnlock();
  logPrintf("OTA: %s", status);
  return true;
}

bool runUpdate(char* err, size_t errLen) {
  if (!fetchLatest(err, errLen)) return false;

  stateLock();
  RuntimeState& st0 = stateData();
  st0.otaChecked = true;
  copyText(st0.otaLatestVersion, sizeof(st0.otaLatestVersion), s_latestVersion);
  copyText(st0.otaReleaseUrl, sizeof(st0.otaReleaseUrl), s_releaseUrl);
  const bool alreadyCurrent = strcmp(s_latestVersion, LABELBUDDY_VERSION) == 0;
  st0.otaUpdateAvailable = !alreadyCurrent;
  stateUnlock();

  if (alreadyCurrent) {
    char status[160];
    snprintf(status, sizeof(status), "Firmware ist aktuell (v%s)", LABELBUDDY_VERSION);
    setProgress(0, status);
    logPrintf("OTA: %s", status);
    return true;
  }

  char status[160];
  snprintf(status, sizeof(status), "Lade firmware.bin v%s (%u kB)...", s_latestVersion,
           static_cast<unsigned>((s_firmwareSize + 1023) / 1024));
  setProgress(1, status);
  logPrintf("OTA: %s", status);

  bool ok = false;
  char detail[128] = {0};
  bool updateStarted = false;
  bool shaInit = false;
  mbedtls_sha256_context shaCtx;
  memset(&shaCtx, 0, sizeof(shaCtx));

  {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(20);
    HTTPClient http;
    http.setTimeout(30000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setRedirectLimit(6);
    http.setUserAgent(kUserAgent);
    http.addHeader("Accept", "application/octet-stream");
    if (!http.begin(client, s_assetUrl)) {
      snprintf(detail, sizeof(detail), "Download konnte nicht gestartet werden");
    } else {
      const int code = http.GET();
      if (code != HTTP_CODE_OK) {
        snprintf(detail, sizeof(detail), "Download fehlgeschlagen (HTTP %d)", code);
      } else {
        const int contentLength = http.getSize();
        if (contentLength > 0 && static_cast<size_t>(contentLength) != s_firmwareSize) {
          snprintf(detail, sizeof(detail), "Dateigroesse weicht von firmware.json ab");
        } else if (!Update.begin(s_firmwareSize)) {
          snprintf(detail, sizeof(detail), "Flash vorbereiten fehlgeschlagen: %s", Update.errorString());
        } else {
          updateStarted = true;
          mbedtls_sha256_init(&shaCtx);
          shaInit = true;
          mbedtls_sha256_starts_ret(&shaCtx, 0);
          WiFiClient* stream = http.getStreamPtr();
          uint8_t buf[2048];
          size_t total = 0;
          uint32_t lastUi = 0;
          uint32_t lastData = millis();
          ok = true;
          while (total < s_firmwareSize) {
            const size_t avail = stream ? stream->available() : 0;
            if (avail == 0) {
              if (!http.connected()) {
                snprintf(detail, sizeof(detail), "Verbindung vor dem Ende des Downloads getrennt (%u von %u Byte)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmwareSize));
                ok = false;
                break;
              }
              if (millis() - lastData > kStallTimeoutMs) {
                snprintf(detail, sizeof(detail), "Download haengt seit 30 s (%u von %u Byte)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmwareSize));
                ok = false;
                break;
              }
              vTaskDelay(pdMS_TO_TICKS(2));
              continue;
            }
            const size_t want = (avail < sizeof(buf)) ? avail : sizeof(buf);
            const size_t remaining = s_firmwareSize - total;
            const size_t take = (want < remaining) ? want : remaining;
            const int n = stream->readBytes(buf, take);
            if (n <= 0) {
              if (!http.connected()) {
                snprintf(detail, sizeof(detail), "Download vorzeitig beendet (%u von %u Byte)", static_cast<unsigned>(total),
                         static_cast<unsigned>(s_firmwareSize));
                ok = false;
                break;
              }
              if (millis() - lastData > kStallTimeoutMs) {
                snprintf(detail, sizeof(detail), "Download haengt seit 30 s (%u von %u Byte)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmwareSize));
                ok = false;
                break;
              }
              vTaskDelay(pdMS_TO_TICKS(2));
              continue;
            }
            lastData = millis();
            if (Update.write(buf, static_cast<size_t>(n)) != static_cast<size_t>(n)) {
              snprintf(detail, sizeof(detail), "Flash-Schreiben fehlgeschlagen: %s", Update.errorString());
              ok = false;
              break;
            }
            mbedtls_sha256_update_ret(&shaCtx, buf, static_cast<size_t>(n));
            total += static_cast<size_t>(n);
            const uint32_t now = millis();
            if (now - lastUi >= 250 || total == s_firmwareSize) {
              lastUi = now;
              const int pct = 1 + static_cast<int>((static_cast<uint64_t>(total) * 97ULL) / s_firmwareSize);
              setProgress(pct, status);
            }
          }

          if (ok) {
            unsigned char digest[32];
            mbedtls_sha256_finish_ret(&shaCtx, digest);
            mbedtls_sha256_free(&shaCtx);
            shaInit = false;
            if (total != s_firmwareSize) {
              snprintf(detail, sizeof(detail), "Download unvollstaendig (%u von %u Byte)", static_cast<unsigned>(total),
                       static_cast<unsigned>(s_firmwareSize));
              ok = false;
            } else {
              char hex[65];
              for (int i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", digest[i]);
              hex[64] = '\0';
              if (strcmp(hex, s_sha256) != 0) {
                snprintf(detail, sizeof(detail), "SHA-256-Pruefsumme stimmt nicht mit firmware.json ueberein");
                ok = false;
              }
            }
          }
        }
      }
      http.end();
    }
  }

  if (shaInit) mbedtls_sha256_free(&shaCtx);
  if (!ok) {
    if (updateStarted) Update.abort();
    setError(err, errLen, detail[0] ? detail : "Unbekannter OTA-Fehler");
    return false;
  }

  setProgress(99, "Pruefsumme OK - Update wird installiert...");
  if (!Update.end(true) || Update.hasError()) {
    char msg[128];
    snprintf(msg, sizeof(msg), "Update abschliessen fehlgeschlagen: %s", Update.errorString());
    Update.abort();
    setError(err, errLen, msg);
    return false;
  }

  logPrintf("OTA erfolgreich: v%s installiert (%u Byte), Neustart...", s_latestVersion, static_cast<unsigned>(s_firmwareSize));
  stateLock();
  RuntimeState& st = stateData();
  st.otaPercent = 100;
  st.otaUpdateAvailable = false;
  char finalStatus[160];
  snprintf(finalStatus, sizeof(finalStatus), "Update auf v%s installiert - Neustart...", s_latestVersion);
  copyText(st.otaStatus, sizeof(st.otaStatus), finalStatus);
  stateUnlock();

  vTaskDelay(pdMS_TO_TICKS(1200));
  Serial.flush();
  ESP.restart();
  return true;
}

void otaTaskEntry(void* arg) {
  const OtaJob job = static_cast<OtaJob>(reinterpret_cast<uintptr_t>(arg));
  logPrintf("OTA: %s gestartet (installiert v%s)", job == OTA_JOB_UPDATE ? "Update" : "Update-Suche", LABELBUDDY_VERSION);

  // Give the print task time to drop the BLE link; this frees enough heap for
  // the TLS handshake and JSON documents.
  for (int i = 0; i < 60 && g_ble.isConnected(); ++i) vTaskDelay(pdMS_TO_TICKS(50));

  char err[160] = {0};
  const bool ok = (job == OTA_JOB_UPDATE) ? runUpdate(err, sizeof(err)) : runCheck(err, sizeof(err));
  if (!ok) {
    const char* reason = err[0] ? err : "Unbekannter Fehler";
    stateLock();
    RuntimeState& st = stateData();
    st.otaBusy = false;
    st.otaPercent = 0;
    char msg[160];
    snprintf(msg, sizeof(msg), "Fehler: %s", reason);
    copyText(st.otaStatus, sizeof(st.otaStatus), msg);
    if (job == OTA_JOB_CHECK) st.otaChecked = true;
    stateUnlock();
    logPrintf("OTA fehlgeschlagen: %s", reason);
  } else {
    stateLock();
    stateData().otaBusy = false;
    stateUnlock();
  }
  vTaskDelete(nullptr);
}

bool startJob(OtaJob job) {
  stateLock();
  if (stateData().otaBusy) {
    stateUnlock();
    return false;
  }
  stateData().otaBusy = true;
  stateData().otaPercent = 0;
  if (job == OTA_JOB_CHECK) {
    stateData().otaUpdateAvailable = false;
    copyText(stateData().otaStatus, sizeof(stateData().otaStatus), "Suche nach Update auf GitHub...");
  } else {
    // Marks the running operation as an update for the UI while it is busy.
    stateData().otaUpdateAvailable = true;
    copyText(stateData().otaStatus, sizeof(stateData().otaStatus), "Update wird vorbereitet...");
  }
  stateUnlock();

  const BaseType_t created = xTaskCreatePinnedToCore(
      otaTaskEntry, "ota", kOtaTaskStack, reinterpret_cast<void*>(static_cast<uintptr_t>(job)), 3, nullptr, 0);
  if (created != pdPASS) {
    stateLock();
    stateData().otaBusy = false;
    copyText(stateData().otaStatus, sizeof(stateData().otaStatus), "Fehler: OTA-Task konnte nicht gestartet werden");
    stateUnlock();
    logPrintf("OTA-Task konnte nicht gestartet werden");
    return false;
  }
  return true;
}

}  // namespace

bool otaStartCheck() { return startJob(OTA_JOB_CHECK); }
bool otaStartUpdate() { return startJob(OTA_JOB_UPDATE); }
