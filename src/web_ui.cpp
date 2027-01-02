#include "web_ui.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WebServer.h>

#include <algorithm>
#include <string.h>
#include <vector>

#include "app_state.h"
#include "bixolon_printer.h"
#include "board.h"
#include "config.h"
#include "network.h"
#include "print_server.h"
#include "ota.h"
#include "ql_protocol.h"
#include "web_assets.h"
#include "web_page.h"

namespace {

WebServer s_web(80);
uint32_t s_sketchSize = 0;
uint32_t s_rebootAt = 0;
char s_logBuf[2300];

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

void trimInPlace(char* s) {
  if (!s) return;
  char* start = s;
  while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') ++start;
  if (start != s) memmove(s, start, strlen(start) + 1);
  size_t n = strlen(s);
  while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = '\0';
}

void lowerInPlace(char* s) {
  for (; *s; ++s) {
    if (*s >= 'A' && *s <= 'Z') *s = static_cast<char>(*s - 'A' + 'a');
  }
}

void sendJsonError(int code, const char* msg) {
  DynamicJsonDocument doc(256);
  doc["ok"] = false;
  doc["error"] = msg;
  String out;
  serializeJson(doc, out);
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(code, "application/json; charset=utf-8", out);
}

void sendJsonOk() {
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

void scheduleReboot(uint32_t delayMs) {
  if (s_rebootAt == 0) s_rebootAt = millis() + delayMs;
  if (s_rebootAt == 0) s_rebootAt = 1;
}

const char* blePhaseText(uint8_t phase, uint8_t printerType) {
  const bool bixolon = printerType == PRINTER_BIXOLON_SPP_R200II;
  switch (phase) {
    case BLE_PHASE_SCANNING:
      return bixolon ? "Suche Bixolon" : "Suche CT221B";
    case BLE_PHASE_CONNECTING:
      return bixolon ? "Verbinde mit Bixolon" : "Verbinde mit CT221B";
    case BLE_PHASE_CONNECTED:
      return "Verbunden";
    case BLE_PHASE_ERROR:
      return "Nicht verbunden";
    default:
      return "Getrennt";
  }
}

const char* printerErrorText(const RuntimeState& st) {
  if (!st.bleConnected) return "nicht verbunden";
  switch (st.ctStatus) {
    case 0x04:
      return "Kein Papier";
    case 0x05:
      return "Deckel offen";
    case 0x01:
      return "Druckerfehler";
    default:
      return "Bereit";
  }
}

void handleRoot() {
  s_web.sendHeader("Cache-Control", "no-cache");
  s_web.send_P(200, "text/html; charset=utf-8", kIndexHtml);
}

void handleLogoPng() {
  s_web.sendHeader("Cache-Control", "public, max-age=86400");
  s_web.send_P(200, "image/png", reinterpret_cast<const char*>(kAssetLogoPng), kAssetLogoPngLen);
}

void handleFaviconSvg() {
  s_web.sendHeader("Cache-Control", "public, max-age=86400");
  s_web.send_P(200, "image/svg+xml", reinterpret_cast<const char*>(kAssetFaviconSvg), kAssetFaviconSvgLen);
}

void handleFaviconIco() {
  s_web.sendHeader("Cache-Control", "public, max-age=86400");
  s_web.send_P(200, "image/x-icon", reinterpret_cast<const char*>(kAssetFaviconIco), kAssetFaviconIcoLen);
}

void handleAppleIcon() {
  s_web.sendHeader("Cache-Control", "public, max-age=86400");
  s_web.send_P(200, "image/png", reinterpret_cast<const char*>(kAssetAppleIconPng), kAssetAppleIconPngLen);
}

void handleStatus() {
  const RuntimeState st = stateSnapshot();
  AppConfig cfg;
  stateLock();
  cfg = g_config;
  stateUnlock();

  DynamicJsonDocument doc(4096);
  doc["fw"] = LABELBUDDY_VERSION;
  doc["uptime"] = millis() / 1000UL;
  doc["heap"] = ESP.getFreeHeap();
  doc["minHeap"] = ESP.getMinFreeHeap();
  doc["maxAlloc"] = ESP.getMaxAllocHeap();
  doc["heapTotal"] = ESP.getHeapSize();
  doc["sketch"] = s_sketchSize;
  doc["freeSketch"] = ESP.getFreeSketchSpace();
  doc["chip"] = ESP.getChipModel();
  doc["board"] = LABELBUDDY_BOARD_NAME;
  doc["boardShort"] = LABELBUDDY_BOARD_SHORT;
  doc["classicBt"] = LABELBUDDY_HAS_CLASSIC_BT != 0;
  doc["otaManifest"] = LABELBUDDY_OTA_MANIFEST;
  doc["cpuMhz"] = ESP.getCpuFreqMHz();
  doc["mac"] = WiFi.macAddress();
  doc["host"] = cfg.hostname;
  doc["printerType"] = cfg.printerType;

  const bool sta = networkStaConnected();
  const bool ap = networkApActive();
  JsonObject w = doc.createNestedObject("wifi");
  w["sta"] = sta;
  w["ap"] = ap;
  w["ssid"] = sta ? WiFi.SSID() : String(cfg.wifiSsid);
  w["ip"] = sta ? WiFi.localIP().toString() : String("");
  w["rssi"] = sta ? WiFi.RSSI() : 0;
  w["apSsid"] = networkApSsid();
  w["apPass"] = networkApPass();
  w["apIp"] = networkApIp().toString();

  JsonObject b = doc.createNestedObject("ble");
  b["phase"] = st.blePhase;
  b["phaseText"] = blePhaseText(st.blePhase, cfg.printerType);
  b["connected"] = st.bleConnected;
  b["device"] = st.bleDevice;
  b["addr"] = st.bleAddr;
  b["rssi"] = st.bleRssi;
  b["mtu"] = st.bleMtu;
  b["battery"] = st.battery;
  b["ctStatusRaw"] = st.ctStatus;
  b["errorText"] = printerErrorText(st);
  b["lastError"] = st.lastError;

  const labelbuddy::TapeSpec* tape = labelbuddy::findTapeSpec(cfg.qlTape);
  JsonObject q = doc.createNestedObject("ql");
  q["port"] = 9100;
  q["tape"] = cfg.qlTape;
  q["tapeLabel"] = tape ? tape->label : "";
  q["client"] = st.clientConnected;
  q["clientIp"] = st.clientIp;
  q["jobs"] = st.jobs;
  q["pages"] = st.pages;
  q["errors"] = st.errors;
  q["lastError"] = st.lastError;
  q["lastInfo"] = st.lastInfo;
  q["lastPrintAgo"] = st.lastPrintMs ? static_cast<long>((millis() - st.lastPrintMs) / 1000UL) : -1;
  q["lastOutWidth"] = st.lastOutWidth;
  q["lastOutRows"] = st.lastOutRows;
  q["lastContentW"] = st.lastContentW;
  q["lastContentH"] = st.lastContentH;
  q["lastOffsetX"] = st.lastOffsetX;
  q["lastOffsetY"] = st.lastOffsetY;
  q["lastScale"] = st.lastScale;
  q["lastSrcRows"] = st.lastSrcRows;
  q["lastTape"] = st.lastTape;

  JsonObject t = doc.createNestedObject("test");
  t["busy"] = st.testBusy || st.testRequested;
  t["ok"] = st.testOk;
  t["message"] = st.testMessage;

  JsonObject o = doc.createNestedObject("ota");
  o["busy"] = st.otaBusy;
  o["percent"] = st.otaPercent;
  o["checked"] = st.otaChecked;
  o["available"] = st.otaUpdateAvailable;
  o["latest"] = st.otaLatestVersion;
  o["status"] = st.otaStatus;
  o["releaseUrl"] = st.otaReleaseUrl;
  o["current"] = LABELBUDDY_VERSION;

  JsonObject c = doc.createNestedObject("config");
  c["wifiSsid"] = cfg.wifiSsid;
  c["wifiPassSet"] = cfg.wifiPass[0] != '\0';
  c["openNetwork"] = cfg.wifiPass[0] == '\0';
  c["hostname"] = cfg.hostname;
  c["qlTape"] = cfg.qlTape;
  c["rollWidthMm"] = cfg.rollWidthMm;
  c["printWidthMm"] = cfg.printWidthMm;
  c["labelHeightMm"] = cfg.labelHeightMm;
  c["gapMm"] = cfg.gapMm;
  c["mediaMode"] = cfg.mediaMode;
  c["density"] = cfg.density;
  c["speed"] = cfg.speed;
  c["orientation"] = cfg.orientation;
  c["fitMode"] = cfg.fitMode;
  c["marginMm"] = cfg.marginMm;
  c["sendMediaSetup"] = cfg.sendMediaSetup;
  c["btName"] = cfg.btName;
  c["btAddr"] = cfg.btAddr;
  c["printerType"] = cfg.printerType;
  c["bixolonAddr"] = cfg.bixolonAddr;
  c["bixolonPin"] = cfg.bixolonPin;
  c["bixolonChannel"] = cfg.bixolonChannel;
  c["bixolonFeedMm"] = cfg.bixolonFeedMm;

  String out;
  serializeJson(doc, out);
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "application/json; charset=utf-8", out);
}

void handleConfigPost() {
  if (!s_web.hasArg("plain") || s_web.arg("plain").length() == 0) {
    sendJsonError(400, "Leerer Body");
    return;
  }
  DynamicJsonDocument doc(2048);
  const DeserializationError err = deserializeJson(doc, s_web.arg("plain"));
  if (err) {
    sendJsonError(400, "Ungueltiges JSON");
    return;
  }
  if (!doc.is<JsonObject>()) {
    sendJsonError(400, "JSON-Objekt erwartet");
    return;
  }

  if (!LABELBUDDY_HAS_CLASSIC_BT && doc["printerType"].is<int>() && doc["printerType"].as<int>() == PRINTER_BIXOLON_SPP_R200II) {
    sendJsonError(400, "Bixolon SPP-R200II (Bluetooth Classic) wird auf dieser Hardware nicht unterstuetzt.");
    return;
  }

  const RuntimeState st = stateSnapshot();
  if (st.clientConnected) {
    sendJsonError(409, "Waehrend eines Druckauftrags kann die Konfiguration nicht gespeichert werden.");
    return;
  }
  if (st.testBusy || st.testRequested) {
    sendJsonError(409, "Waehrend eines Testdrucks kann die Konfiguration nicht gespeichert werden.");
    return;
  }
  if (st.otaBusy) {
    sendJsonError(409, "Waehrend eines Firmware-Updates kann die Konfiguration nicht gespeichert werden.");
    return;
  }

  AppConfig c;
  stateLock();
  c = g_config;
  stateUnlock();
  char addrTmp[40] = {0};

  auto getString = [&](const char* key, char* dst, size_t dstSize) -> bool {
    if (!doc.containsKey(key)) return true;
    if (!doc[key].is<const char*>()) return false;
    copyText(dst, dstSize, doc[key].as<const char*>());
    return true;
  };
  auto getUInt = [&](const char* key, uint32_t& out) -> bool {
    if (!doc.containsKey(key)) return true;
    if (!doc[key].is<int>() && !doc[key].is<unsigned int>() && !doc[key].is<long>()) return false;
    const long v = doc[key].as<long>();
    if (v < 0 || v > 65535) return false;
    out = static_cast<uint32_t>(v);
    return true;
  };
  auto getBool = [&](const char* key, bool& out) -> bool {
    if (!doc.containsKey(key)) return true;
    if (!doc[key].is<bool>()) return false;
    out = doc[key].as<bool>();
    return true;
  };

  bool ok = true;
  ok = ok && getString("wifiSsid", c.wifiSsid, sizeof(c.wifiSsid));
  ok = ok && getString("hostname", c.hostname, sizeof(c.hostname));
  ok = ok && getString("qlTape", c.qlTape, sizeof(c.qlTape));
  ok = ok && getString("btName", c.btName, sizeof(c.btName));
  ok = ok && getString("btAddr", addrTmp, sizeof(addrTmp));
  char bixAddrTmp[40] = {0};
  ok = ok && getString("bixolonAddr", bixAddrTmp, sizeof(bixAddrTmp));
  ok = ok && getString("bixolonPin", c.bixolonPin, sizeof(c.bixolonPin));

  // Password handling: empty input keeps the stored password, unless the open
  // network checkbox was ticked.
  bool openNetwork = false;
  if (doc.containsKey("openNetwork")) {
    if (!doc["openNetwork"].is<bool>()) ok = false;
    else openNetwork = doc["openNetwork"].as<bool>();
  }
  if (openNetwork) {
    c.wifiPass[0] = '\0';
  } else if (doc.containsKey("wifiPass") && doc["wifiPass"].is<const char*>()) {
    const char* pass = doc["wifiPass"].as<const char*>();
    if (pass && pass[0] != '\0') copyText(c.wifiPass, sizeof(c.wifiPass), pass);
  }

  trimInPlace(c.hostname);
  lowerInPlace(c.hostname);
  trimInPlace(c.qlTape);
  trimInPlace(c.btName);
  trimInPlace(addrTmp);
  trimInPlace(bixAddrTmp);
  trimInPlace(c.bixolonPin);

  uint32_t v = 0;
  v = 0; if (ok && getUInt("printerType", v)) c.printerType = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("bixolonChannel", v)) c.bixolonChannel = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("bixolonFeedMm", v)) c.bixolonFeedMm = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("rollWidthMm", v)) c.rollWidthMm = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("printWidthMm", v)) c.printWidthMm = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("labelHeightMm", v)) c.labelHeightMm = static_cast<uint16_t>(v); else ok = false;
  v = 0; if (ok && getUInt("gapMm", v)) c.gapMm = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("mediaMode", v)) c.mediaMode = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("density", v)) c.density = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("speed", v)) c.speed = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("orientation", v)) c.orientation = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("fitMode", v)) c.fitMode = static_cast<uint8_t>(v); else ok = false;
  v = 0; if (ok && getUInt("marginMm", v)) c.marginMm = static_cast<uint8_t>(v); else ok = false;
  if (ok) { ok = getBool("sendMediaSetup", c.sendMediaSetup); }

  if (!ok) {
    sendJsonError(400, "Ungueltiger Feldtyp in der Konfiguration.");
    return;
  }
  if (!configNormalizeAddr(addrTmp, c.btAddr, sizeof(c.btAddr))) {
    sendJsonError(400, "CT221B-Adresse ist ungueltig (Format aa:bb:cc:dd:ee:ff).");
    return;
  }
  if (!configNormalizeAddr(bixAddrTmp, c.bixolonAddr, sizeof(c.bixolonAddr))) {
    sendJsonError(400, "Bixolon-Adresse ist ungueltig (Format aa:bb:cc:dd:ee:ff).");
    return;
  }
  char vErr[128];
  if (!configValidate(c, vErr, sizeof(vErr))) {
    sendJsonError(400, vErr);
    return;
  }

  stateLock();
  g_config = c;
  stateUnlock();
  if (!configSave()) {
    sendJsonError(500, "Konfiguration konnte nicht im Flash gespeichert werden.");
    return;
  }
  logPrintf("Konfiguration gespeichert (QL-Band %s, Ziel %s, %ux%u mm) - Neustart", c.qlTape,
            c.printerType == PRINTER_BIXOLON_SPP_R200II ? "Bixolon SPP-R200II" : "CT221B", c.printWidthMm,
            c.labelHeightMm);
  sendJsonOk();
  scheduleReboot(900);
}

void handleReboot() {
  if (stateSnapshot().otaBusy) {
    sendJsonError(409, "Waehrend eines Firmware-Updates ist kein Neustart moeglich.");
    return;
  }
  logPrintf("Neustart ueber Weboberflaeche angefordert");
  sendJsonOk();
  scheduleReboot(700);
}

void handleTestPrint() {
  const RuntimeState st = stateSnapshot();
  if (st.testBusy || st.testRequested) {
    sendJsonError(409, "Ein Testdruck laeuft bereits.");
    return;
  }
  if (st.clientConnected) {
    sendJsonError(409, "Waehrend eines Druckauftrags ist kein Testdruck moeglich.");
    return;
  }
  if (st.otaBusy) {
    sendJsonError(409, "Waehrend eines Firmware-Updates ist kein Testdruck moeglich.");
    return;
  }
  stateLock();
  stateData().testRequested = true;
  stateData().testBusy = true;
  stateData().testOk = false;
  copyText(stateData().testMessage, sizeof(stateData().testMessage), "Testdruck wird vorbereitet...");
  stateUnlock();
  logPrintf("Testdruck ueber Weboberflaeche angefordert");
  sendJsonOk();
}

void handleBleReconnect() {
  stateLock();
  stateData().reconnectRequested = true;
  stateUnlock();
  logPrintf("BLE-Reconnect ueber Weboberflaeche angefordert");
  sendJsonOk();
}

void handleBleForget() {
  stateLock();
  stateData().forgetRequested = true;
  stateData().reconnectRequested = false;
  stateUnlock();
  logPrintf("BLE-Adresse vergessen ueber Weboberflaeche angefordert");
  sendJsonOk();
}

void handleOtaCheck() {
  const RuntimeState st = stateSnapshot();
  if (st.otaBusy) {
    sendJsonError(409, "Ein Firmware-Update laeuft bereits.");
    return;
  }
  if (st.clientConnected || st.testBusy || st.testRequested) {
    sendJsonError(409, "Waehrend eines Druckauftrags ist keine Update-Suche moeglich.");
    return;
  }
  if (!networkStaConnected()) {
    sendJsonError(409, "Keine WLAN-Verbindung - GitHub-Update nicht moeglich.");
    return;
  }
  if (!otaStartCheck()) {
    sendJsonError(409, "Update-Suche konnte nicht gestartet werden.");
    return;
  }
  logPrintf("OTA-Suche ueber Weboberflaeche angefordert");
  sendJsonOk();
}

void handleOtaUpdate() {
  const RuntimeState st = stateSnapshot();
  if (st.otaBusy) {
    sendJsonError(409, "Ein Firmware-Update laeuft bereits.");
    return;
  }
  if (st.clientConnected || st.testBusy || st.testRequested) {
    sendJsonError(409, "Waehrend eines Druckauftrags ist kein Firmware-Update moeglich.");
    return;
  }
  if (!networkStaConnected()) {
    sendJsonError(409, "Keine WLAN-Verbindung - GitHub-Update nicht moeglich.");
    return;
  }
  if (!otaStartUpdate()) {
    sendJsonError(409, "Firmware-Update konnte nicht gestartet werden.");
    return;
  }
  logPrintf("Firmware-Update ueber Weboberflaeche angefordert");
  sendJsonOk();
}

void handleBixolonCalibrate() {
  const RuntimeState st = stateSnapshot();
  if (!LABELBUDDY_HAS_CLASSIC_BT) {
    sendJsonError(409, "Bixolon SPP-R200II (Bluetooth Classic) wird auf dieser Hardware nicht unterstuetzt.");
    return;
  }
  if (g_config.printerType != PRINTER_BIXOLON_SPP_R200II) {
    sendJsonError(409, "Label-Kalibrierung ist nur im Bixolon-Modus verfuegbar.");
    return;
  }
  if (st.otaBusy || st.clientConnected || st.testBusy || st.testRequested) {
    sendJsonError(409, "Waehrend Druck oder Update ist keine Kalibrierung moeglich.");
    return;
  }
  if (g_config.mediaMode == 2) {
    sendJsonError(409, "Kalibrierung nur im Label-Modus (Gap/Schwarzmarke), nicht bei EndlosPapier.");
    return;
  }
  if (!st.bleConnected) {
    sendJsonError(409, "Bixolon SPP-R200II ist nicht verbunden.");
    return;
  }
  stateLock();
  stateData().bixolonCalibrateRequested = true;
  stateUnlock();
  logPrintf("Bixolon-Label-Kalibrierung ueber Weboberflaeche angefordert");
  sendJsonOk();
}

void handleBtScan() {
  const RuntimeState st = stateSnapshot();
  if (!LABELBUDDY_HAS_CLASSIC_BT) {
    sendJsonError(409, "Bluetooth Classic wird auf dieser Hardware nicht unterstuetzt.");
    return;
  }
  if (g_config.printerType != PRINTER_BIXOLON_SPP_R200II) {
    sendJsonError(409, "Bluetooth-Classic-Suche ist nur im Bixolon-Modus verfuegbar.");
    return;
  }
  if (st.otaBusy || st.clientConnected || st.testBusy || st.testRequested) {
    sendJsonError(409, "Waehrend Druck oder Update ist keine Bluetooth-Suche moeglich.");
    return;
  }
  stateLock();
  stateData().btScanBusy = true;
  stateUnlock();
  logPrintf("BT-Scan: warte auf Pause des Drucker-Tasks...");
  // Give the print task a moment to park its reconnect loop.
  bool paused = false;
  for (int i = 0; i < 240; ++i) {
    if (g_printServer.otaBlePaused()) {
      paused = true;
      break;
    }
    delay(50);
  }
  if (!paused) {
    stateLock();
    stateData().btScanBusy = false;
    stateUnlock();
    logPrintf("BT-Scan: Drucker-Task war nicht pausiert");
    sendJsonError(409, "Drucker-Task ist gerade besetzt - bitte kurz warten und erneut suchen.");
    return;
  }
  logPrintf("BT-Scan: Suche gestartet (6 s)...");
  std::vector<BixolonScanDevice> devices = g_bixolon.scanDevices(6);
  stateLock();
  stateData().btScanBusy = false;
  stateUnlock();
  logPrintf("BT-Scan: %u Geraete gefunden", static_cast<unsigned>(devices.size()));

  DynamicJsonDocument doc(4096);
  JsonArray arr = doc.to<JsonArray>();
  for (const BixolonScanDevice& d : devices) {
    JsonObject o = arr.createNestedObject();
    o["name"] = d.name;
    o["addr"] = d.addr;
    o["rssi"] = d.rssi;
  }
  String out;
  serializeJson(doc, out);
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "application/json; charset=utf-8", out);
}

void handleWifiScan() {
  const RuntimeState st = stateSnapshot();
  if (st.otaBusy) {
    sendJsonError(409, "WLAN-Scan waehrend eines Firmware-Updates nicht moeglich.");
    return;
  }
  if (st.clientConnected || st.testBusy || st.testRequested) {
    sendJsonError(409, "WLAN-Scan waehrend eines Druckauftrags nicht moeglich.");
    return;
  }

  int n = WiFi.scanNetworks(false, false, false, 300);
  if (n < 0) {
    // In pure AP mode the station interface may need to be enabled for a scan.
    WiFi.mode(WIFI_AP_STA);
    delay(100);
    n = WiFi.scanNetworks(false, false, false, 300);
  }

  struct Net {
    String ssid;
    int rssi;
    bool enc;
  };
  std::vector<Net> nets;
  for (int i = 0; i < n; ++i) {
    const String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;
    bool seen = false;
    for (const Net& e : nets) {
      if (e.ssid == ssid) {
        seen = true;
        break;
      }
    }
    if (seen) continue;
    Net e;
    e.ssid = ssid;
    e.rssi = WiFi.RSSI(i);
    e.enc = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    nets.push_back(e);
  }
  WiFi.scanDelete();
  std::sort(nets.begin(), nets.end(), [](const Net& a, const Net& b) { return a.rssi > b.rssi; });

  DynamicJsonDocument doc(6144);
  JsonArray arr = doc.to<JsonArray>();
  const size_t limit = std::min<size_t>(nets.size(), 25);
  for (size_t i = 0; i < limit; ++i) {
    JsonObject o = arr.createNestedObject();
    o["ssid"] = nets[i].ssid;
    o["rssi"] = nets[i].rssi;
    o["enc"] = nets[i].enc;
  }
  String out;
  serializeJson(doc, out);
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "application/json; charset=utf-8", out);
}

void handleLogs() {
  logCopy(s_logBuf, sizeof(s_logBuf));
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "text/plain; charset=utf-8", s_logBuf);
}

void handleNotFound() {
  if (s_web.method() == HTTP_GET && networkApActive() && !s_web.uri().startsWith("/api/")) {
    const String target = String("http://") + networkApIp().toString() + "/";
    s_web.sendHeader("Location", target, true);
    s_web.send(302, "text/plain; charset=utf-8", "Konfiguration: " + target);
    return;
  }
  if (s_web.uri().startsWith("/api/")) {
    sendJsonError(404, "Unbekannte API-Adresse");
  } else {
    s_web.send(404, "text/plain; charset=utf-8", "Nicht gefunden");
  }
}

}  // namespace

void webBegin() {
  // ESP.getSketchSize() calls esp_image_verify()/bootloader_mmap(), which is
  // not reentrant. Cache it at boot so periodic /api/status polls cannot race
  // with the OTA task validating the new partition.
  s_sketchSize = ESP.getSketchSize();
  s_web.on("/", HTTP_GET, handleRoot);
  s_web.on("/favicon.ico", HTTP_GET, handleFaviconIco);
  s_web.on("/favicon.svg", HTTP_GET, handleFaviconSvg);
  s_web.on("/assets/logo.png", HTTP_GET, handleLogoPng);
  s_web.on("/assets/bambutagger.png", HTTP_GET, handleAppleIcon);
  s_web.on("/assets/apple-touch-icon.png", HTTP_GET, handleAppleIcon);
  s_web.on("/api/status", HTTP_GET, handleStatus);
  s_web.on("/api/config", HTTP_POST, handleConfigPost);
  s_web.on("/api/reboot", HTTP_POST, handleReboot);
  s_web.on("/api/test", HTTP_POST, handleTestPrint);
  s_web.on("/api/ble/reconnect", HTTP_POST, handleBleReconnect);
  s_web.on("/api/ble/forget", HTTP_POST, handleBleForget);
  s_web.on("/api/bixolon/calibrate", HTTP_POST, handleBixolonCalibrate);
  s_web.on("/api/bt/scan", HTTP_GET, handleBtScan);
  s_web.on("/api/ota/check", HTTP_POST, handleOtaCheck);
  s_web.on("/api/ota/update", HTTP_POST, handleOtaUpdate);
  s_web.on("/api/scan/wifi", HTTP_GET, handleWifiScan);
  s_web.on("/api/logs", HTTP_GET, handleLogs);
  s_web.onNotFound(handleNotFound);
  s_web.begin();
  logPrintf("Weboberflaeche auf Port 80 gestartet");
}

void webLoop() {
  s_web.handleClient();
  if (s_rebootAt != 0 && static_cast<int32_t>(millis() - s_rebootAt) >= 0) {
    s_rebootAt = 1;
    logPrintf("Starte neu...");
    Serial.flush();
    delay(100);
    ESP.restart();
  }
}
