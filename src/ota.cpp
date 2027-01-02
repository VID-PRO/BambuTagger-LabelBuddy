#include "ota.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ctype.h>
#include <mbedtls/sha256.h>
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "bixolon_printer.h"
#include "ble_printer.h"
#include "board.h"
#include "config.h"
#include "network.h"
#include "print_server.h"

namespace {

// GitHub serves the assets of the latest published release under these stable
// redirect URLs. This avoids the GitHub API JSON (8+ kB, low heap headroom on
// the Atom Lite) and its unauthenticated rate limit. Each hardware build uses
// its own manifest/app pair so Atom Lite and ESP32-S3 SuperMini never install
// each other's firmware.
constexpr const char* kManifestUrl =
    "https://github.com/VID-PRO/BambuTagger-LabelBuddy/releases/latest/download/" LABELBUDDY_OTA_MANIFEST;
constexpr const char* kFirmwareUrl =
    "https://github.com/VID-PRO/BambuTagger-LabelBuddy/releases/latest/download/" LABELBUDDY_OTA_FIRMWARE;
constexpr const char* kReleaseUrl = "https://github.com/VID-PRO/BambuTagger-LabelBuddy/releases/latest";
constexpr const char* kUserAgent = "BambuTagger-LabelBuddy/" LABELBUDDY_VERSION;
// partitions_labelbuddy.csv provides 0x1F0000 byte OTA app slots.
constexpr size_t kMaxFirmwareSize = 0x1F0000;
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
bool s_bleReleased = false;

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

void parseVersionNumbers(const char* v, int& major, int& minor, int& patch, bool& suffix) {
  major = minor = patch = 0;
  suffix = false;
  if (!v) return;
  int n = sscanf(v, "%d.%d.%d", &major, &minor, &patch);
  (void)n;
  suffix = strchr(v, '-') != nullptr || strchr(v, '+') != nullptr;
}

// True if the release version `latest` should be installed over `current`.
// A dev/prerelease build with the same numeric version can update to the final
// release, but an installed 1.4.0-dev must not "update" to an older 1.3.x tag.
bool isUpdateNewer(const char* latest, const char* current) {
  if (!latest || !current) return false;
  if (strcmp(latest, current) == 0) return false;
  int lmaj, lmin, lpat, cmaj, cmin, cpat;
  bool lsuf = false, csuf = false;
  parseVersionNumbers(latest, lmaj, lmin, lpat, lsuf);
  parseVersionNumbers(current, cmaj, cmin, cpat, csuf);
  if (lmaj != cmaj) return lmaj > cmaj;
  if (lmin != cmin) return lmin > cmin;
  if (lpat != cpat) return lpat > cpat;
  // Same numeric version: only a non-prerelease update replaces a prerelease.
  return csuf && !lsuf;
}

bool fetchText(const char* url, String& out, char* err, size_t errLen) {
  for (int attempt = 1; attempt <= 3; ++attempt) {
    bool retry = false;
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
        retry = true;
      } else {
        const int code = http.GET();
        if (code == HTTP_CODE_NOT_FOUND) {
          char msg[128];
          snprintf(msg, sizeof(msg), "Kein GitHub-Release oder keine %s gefunden (HTTP 404)",
                   LABELBUDDY_OTA_MANIFEST);
          setError(err, errLen, msg);
        } else if (code != HTTP_CODE_OK) {
          char msg[96];
          snprintf(msg, sizeof(msg), "Download fehlgeschlagen (HTTP %d)", code);
          setError(err, errLen, msg);
          retry = (code < 0 || code >= 500 || code == 429);
        } else if (http.getSize() > 65536) {
          setError(err, errLen, "Serverantwort ist unerwartet gross");
        } else {
          out = http.getString();
          if (out.length() > 0) {
            http.end();
            client.stop();
            return true;
          }
          setError(err, errLen, "Serverantwort ist leer");
          retry = true;
        }
        http.end();
      }
      // HTTPClient does not own the WiFiClient: stop() releases the mbedTLS
      // context and buffers before the next HTTPS connection is opened.
      client.stop();
    }
    if (!retry) return false;
    if (attempt < 3) {
      logPrintf("OTA: Manifest-Abruf Versuch %d fehlgeschlagen (%s), neuer Versuch...", attempt, err ? err : "");
      vTaskDelay(pdMS_TO_TICKS(800));
    }
  }
  return false;
}

// Reads the variant's OTA manifest from the latest GitHub release via the
// stable /releases/latest/download/ redirect and fills the s_* globals.
bool fetchLatest(char* err, size_t errLen) {
  setProgress(-1, "Frage GitHub nach dem neuesten Release ab...");
  String manifestText;
  if (!fetchText(kManifestUrl, manifestText, err, errLen)) return false;

  DynamicJsonDocument m(768);
  const DeserializationError je = deserializeJson(m, manifestText);
  if (je) {
    char msg[128];
    snprintf(msg, sizeof(msg), "%s nicht lesbar (%s)", LABELBUDDY_OTA_MANIFEST, je.c_str());
    setError(err, errLen, msg);
    return false;
  }
  const char* ver = m["version"] | "";
  const char* sha = m["sha256"] | "";
  const size_t size = m["size"] | 0;
  const char* file = m["file"] | LABELBUDDY_OTA_FIRMWARE;
  if (!validVersion(ver)) {
    char msg[128];
    snprintf(msg, sizeof(msg), "%s enthaelt keine gueltige Version", LABELBUDDY_OTA_MANIFEST);
    setError(err, errLen, msg);
    return false;
  }
  if (!validSha256(sha)) {
    char msg[128];
    snprintf(msg, sizeof(msg), "%s enthaelt keine gueltige SHA-256-Pruefsumme", LABELBUDDY_OTA_MANIFEST);
    setError(err, errLen, msg);
    return false;
  }
  if (size < 65536 || size > kMaxFirmwareSize) {
    char msg[128];
    snprintf(msg, sizeof(msg), "Firmwaregroesse in %s ist unplausibel", LABELBUDDY_OTA_MANIFEST);
    setError(err, errLen, msg);
    return false;
  }
  if (strcmp(file, LABELBUDDY_OTA_FIRMWARE) != 0) {
    char msg[128];
    snprintf(msg, sizeof(msg), "%s verweist auf eine unbekannte Datei", LABELBUDDY_OTA_MANIFEST);
    setError(err, errLen, msg);
    return false;
  }
  copyText(s_latestVersion, sizeof(s_latestVersion), ver);
  lowerCopy(s_sha256, sizeof(s_sha256), sha);
  s_firmwareSize = size;
  copyText(s_assetUrl, sizeof(s_assetUrl), kFirmwareUrl);
  copyText(s_releaseUrl, sizeof(s_releaseUrl), kReleaseUrl);
  return true;
}

bool runCheck(char* err, size_t errLen) {
  if (!fetchLatest(err, errLen)) return false;
  const bool available = isUpdateNewer(s_latestVersion, LABELBUDDY_VERSION);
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

bool downloadOnce(const char* status, char* err, size_t errLen) {
  char detail[128] = {0};
  bool ok = false;
  bool updateStarted = false;
  bool shaInit = false;
  mbedtls_sha256_context shaCtx;
  memset(&shaCtx, 0, sizeof(shaCtx));

  {
    WiFiClientSecure client;
    client.setInsecure();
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
          snprintf(detail, sizeof(detail), "Dateigroesse weicht von %s ab", LABELBUDDY_OTA_MANIFEST);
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
                snprintf(detail, sizeof(detail), "SHA-256-Pruefsumme stimmt nicht mit %s ueberein",
                         LABELBUDDY_OTA_MANIFEST);
                ok = false;
              }
            }
          }
        }
      }
      http.end();
      client.stop();
    }
  }

  if (shaInit) mbedtls_sha256_free(&shaCtx);
  if (!ok) {
    if (updateStarted) Update.abort();
    setError(err, errLen, detail[0] ? detail : "Unbekannter OTA-Fehler");
    return false;
  }
  return true;
}

bool runUpdate(char* err, size_t errLen) {
  // Release the active Bluetooth stack (NimBLE or Bluedroid Classic) and BT
  // controller memory before the first HTTPS request. Keeping Bluetooth
  // initialized during the TLS handshake leaves too little free heap and can
  // reset the Atom Lite. Bluetooth is restored by the reboot at update end.
  if (g_config.printerType == PRINTER_BIXOLON_SPP_R200II) {
    g_bixolon.shutdownForOta();
  } else {
    g_ble.shutdownForOta();
  }
  s_bleReleased = true;

  if (!fetchLatest(err, errLen)) return false;

  stateLock();
  RuntimeState& st0 = stateData();
  st0.otaChecked = true;
  copyText(st0.otaLatestVersion, sizeof(st0.otaLatestVersion), s_latestVersion);
  copyText(st0.otaReleaseUrl, sizeof(st0.otaReleaseUrl), s_releaseUrl);
  const bool alreadyCurrent = !isUpdateNewer(s_latestVersion, LABELBUDDY_VERSION);
  st0.otaUpdateAvailable = !alreadyCurrent;
  stateUnlock();

  if (alreadyCurrent) {
    char status[160];
    snprintf(status, sizeof(status), "Firmware ist aktuell (v%s)", LABELBUDDY_VERSION);
    setProgress(0, status);
    logPrintf("OTA: %s", status);
    // BLE was already shut down for the update attempt; reboot restores it.
    vTaskDelay(pdMS_TO_TICKS(1800));
    Serial.flush();
    ESP.restart();
    return true;
  }

  char status[160];
  snprintf(status, sizeof(status), "Lade " LABELBUDDY_OTA_FIRMWARE " v%s (%u kB)...", s_latestVersion,
           static_cast<unsigned>((s_firmwareSize + 1023) / 1024));
  setProgress(1, status);
  logPrintf("OTA: %s (Heap %u Byte)", status, static_cast<unsigned>(ESP.getFreeHeap()));

  bool ok = false;
  for (int attempt = 1; attempt <= 3; ++attempt) {
    char derr[160] = {0};
    if (downloadOnce(status, derr, sizeof(derr))) {
      ok = true;
      break;
    }
    setError(err, errLen, derr);
    if (attempt < 3) {
      logPrintf("OTA: Download Versuch %d fehlgeschlagen (%s), neuer Versuch...", attempt, derr);
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }
  if (!ok) return false;

  setProgress(99, "Pruefsumme OK - Update wird installiert...");
  const esp_partition_t* nextPart = esp_ota_get_next_update_partition(nullptr);
  if (!Update.end(true) || Update.hasError()) {
    char updErr[96];
    snprintf(updErr, sizeof(updErr), "%s", Update.errorString());
    logPrintf("OTA: Update.end Fehler: %s", updErr);
    Update.abort();
    // In rare cases esp_ota_set_boot_partition() inside Update.end() reports a
    // transient activation error although the image was written and verified.
    // Retry the activation directly before giving up.
    bool activated = false;
    if (nextPart) {
      for (int attempt = 1; attempt <= 3 && !activated; ++attempt) {
        const esp_err_t setErr = esp_ota_set_boot_partition(nextPart);
        if (setErr == ESP_OK) {
          activated = true;
          logPrintf("OTA: Aktivierung im Versuch %d erfolgreich", attempt);
          break;
        }
        logPrintf("OTA: Aktivierung Versuch %d fehlgeschlagen: %s (%d)", attempt,
                  esp_err_to_name(setErr), static_cast<int>(setErr));
        if (attempt < 3) vTaskDelay(pdMS_TO_TICKS(400));
      }
    }
    if (!activated) {
      char msg[160];
      snprintf(msg, sizeof(msg), "Update abschliessen fehlgeschlagen: %s", updErr);
      setError(err, errLen, msg);
      return false;
    }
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

  vTaskDelay(pdMS_TO_TICKS(1500));
  Serial.flush();
  ESP.restart();
  return true;
}

void otaTaskEntry(void* arg) {
  const OtaJob job = static_cast<OtaJob>(reinterpret_cast<uintptr_t>(arg));
  logPrintf("OTA: %s gestartet (installiert v%s)", job == OTA_JOB_UPDATE ? "Update" : "Update-Suche", LABELBUDDY_VERSION);

  // Wait until the print task has fully disconnected BLE and parked itself.
  // Only then is it safe to deinitialize NimBLE or to reuse the heap.
  for (int i = 0; i < 200 && !g_printServer.otaBlePaused(); ++i) vTaskDelay(pdMS_TO_TICKS(50));
  if (!g_printServer.otaBlePaused()) {
    logPrintf("OTA: Warnung - BLE-Pause nicht bestaetigt, fahre fort");
  }

  const bool bixolonCheck = (job == OTA_JOB_CHECK && g_config.printerType == PRINTER_BIXOLON_SPP_R200II);
  if (bixolonCheck) {
    // The Bixolon/Bluedroid Classic stack leaves too little heap for a TLS
    // manifest request. Release it for the check and reboot afterwards to
    // restore Bluetooth; the check result is kept in RTC memory.
    g_bixolon.shutdownForOta();
    s_bleReleased = true;
  }

  char err[160] = {0};
  const bool ok = (job == OTA_JOB_UPDATE) ? runUpdate(err, sizeof(err)) : runCheck(err, sizeof(err));
  if (!ok) {
    const char* reason = err[0] ? err : "Unbekannter Fehler";
    stateLock();
    RuntimeState& st = stateData();
    st.otaBusy = s_bleReleased;  // keep the print task paused while rebooting
    st.otaPercent = 0;
    char msg[160];
    snprintf(msg, sizeof(msg), s_bleReleased ? "Fehler: %s - Neustart..." : "Fehler: %s", reason);
    copyText(st.otaStatus, sizeof(st.otaStatus), msg);
    if (job == OTA_JOB_CHECK) st.otaChecked = true;
    stateUnlock();
    logPrintf("OTA fehlgeschlagen: %s", reason);
    if (bixolonCheck) stateOtaSavePersist();
    if (s_bleReleased) {
      // Bluetooth memory was returned to the heap; a reboot restores the stack.
      vTaskDelay(pdMS_TO_TICKS(2000));
      Serial.flush();
      ESP.restart();
    }
  } else {
    stateLock();
    stateData().otaBusy = bixolonCheck;
    stateUnlock();
    if (bixolonCheck) {
      stateOtaSavePersist();
      vTaskDelay(pdMS_TO_TICKS(1800));
      Serial.flush();
      ESP.restart();
      return;
    }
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

  // In Bixolon mode the Bluedroid Classic stack leaves only ~20 KB free heap
  // (Atom Lite only; the ESP32-S3 SuperMini has no Bluetooth Classic).
  // The OTA task stack alone needs 14 KB, so park the print task, shut down
  // Bluetooth and release its memory BEFORE creating the OTA task. This also
  // gives the manifest TLS handshake plenty of headroom.
  if (g_config.printerType == PRINTER_BIXOLON_SPP_R200II) {
    bool paused = false;
    for (int i = 0; i < 240; ++i) {
      if (g_printServer.otaBlePaused()) {
        paused = true;
        break;
      }
      vTaskDelay(pdMS_TO_TICKS(50));
    }
    if (!paused) {
      stateLock();
      stateData().otaBusy = false;
      copyText(stateData().otaStatus, sizeof(stateData().otaStatus), "Fehler: Drucker-Task konnte nicht pausiert werden");
      stateUnlock();
      return false;
    }
    g_bixolon.shutdownForOta();
    s_bleReleased = true;
  }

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
