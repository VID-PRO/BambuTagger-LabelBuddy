#include "config.h"

#include <Arduino.h>

#include "board.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <string.h>

AppConfig g_config;

namespace {

Preferences s_prefs;

void copyString(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

bool isHostnameChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

}  // namespace

void configDefaults(AppConfig& c) {
  memset(&c, 0, sizeof(c));
  c.wifiSsid[0] = '\0';
  c.wifiPass[0] = '\0';
  copyString(c.hostname, sizeof(c.hostname), "bambutagger-labelbuddy");
  copyString(c.qlTape, sizeof(c.qlTape), "50");
  copyString(c.btName, sizeof(c.btName), "CT221B");
  c.btAddr[0] = '\0';
  c.printerType = PRINTER_CT221B;
  c.bixolonAddr[0] = '\0';
  copyString(c.bixolonPin, sizeof(c.bixolonPin), "0000");
  c.bixolonChannel = 0;
  c.bixolonFeedMm = 3;
  c.rollWidthMm = 50;
  c.printWidthMm = 48;
  c.labelHeightMm = 30;
  c.gapMm = 2;
  c.mediaMode = 0;
  c.density = 8;
  c.speed = 3;
  c.sendMediaSetup = true;
  c.orientation = labelbuddy::ORIENT_AUTO;
  c.fitMode = 0;
  c.marginMm = 1;
}

bool configNormalizeAddr(const char* in, char* out, size_t outLen) {
  if (!out || outLen < 18) return false;
  out[0] = '\0';
  if (!in) return true;
  while (*in == ' ') ++in;
  if (*in == '\0') return true;

  // Accept aa:bb:cc:dd:ee:ff, AA-BB-..., or plain 12 hex digits.
  int nibbles[12];
  int n = 0;
  const char* p = in;
  while (*p && n < 12) {
    char ch = *p++;
    if (ch == ':' || ch == '-') continue;
    int v = hexVal(ch);
    if (v < 0) return false;
    nibbles[n++] = v;
  }
  while (*p == ' ') ++p;
  if (*p != '\0' || n != 12) return false;
  static const char* kHex = "0123456789abcdef";
  for (int i = 0; i < 6; ++i) {
    if (i) out[i * 3 - 1] = ':';
    out[i * 3] = kHex[nibbles[i * 2]];
    out[i * 3 + 1] = kHex[nibbles[i * 2 + 1]];
  }
  out[17] = '\0';
  return true;
}

bool configValidate(const AppConfig& c, char* err, size_t errLen) {
  auto fail = [&](const char* msg) {
    if (err && errLen) copyString(err, errLen, msg);
    return false;
  };
  if (strlen(c.wifiSsid) > 32) return fail("WLAN-Name ist zu lang (max. 32 Zeichen).");
  if (strlen(c.wifiPass) > 64) return fail("WLAN-Passwort ist zu lang (max. 64 Zeichen).");
  if (strlen(c.wifiPass) > 0 && strlen(c.wifiPass) < 8) return fail("WLAN-Passwort muss mindestens 8 Zeichen haben (oder leer fuer offenes WLAN).");

  const size_t hl = strlen(c.hostname);
  if (hl < 1 || hl > 31) return fail("Hostname muss 1 bis 31 Zeichen lang sein.");
  for (size_t i = 0; i < hl; ++i) {
    if (!isHostnameChar(c.hostname[i])) return fail("Hostname: nur Kleinbuchstaben, Ziffern und Bindestriche erlaubt.");
  }
  if (c.hostname[0] == '-' || c.hostname[hl - 1] == '-') return fail("Hostname darf nicht mit einem Bindestrich beginnen oder enden.");

  if (!labelbuddy::findTapeSpec(c.qlTape)) return fail("Unbekanntes virtuelles QL-Band.");
  if (strlen(c.btName) > sizeof(c.btName) - 1) return fail("Bluetooth-Namensfilter ist zu lang.");
  if (c.printerType > PRINTER_BIXOLON_SPP_R200II) return fail("Ungueltiges Zielgeraet.");
  if (!LABELBUDDY_HAS_CLASSIC_BT && c.printerType == PRINTER_BIXOLON_SPP_R200II) {
    return fail("Bixolon SPP-R200II (Bluetooth Classic) wird auf dieser Hardware nicht unterstuetzt.");
  }
  char addr[20];
  if (!configNormalizeAddr(c.btAddr, addr, sizeof(addr))) return fail("CT221B-Adresse ist ungueltig (Format aa:bb:cc:dd:ee:ff).");
  if (!configNormalizeAddr(c.bixolonAddr, addr, sizeof(addr))) return fail("Bixolon-Adresse ist ungueltig (Format aa:bb:cc:dd:ee:ff).");
  if (strlen(c.bixolonPin) > 16) return fail("Bixolon-PIN ist zu lang (max. 16 Zeichen).");
  if (c.bixolonChannel > 30) return fail("Bixolon-SPP-Kanal muss zwischen 0 und 30 liegen.");
  if (c.bixolonFeedMm > 31) return fail("Bixolon-Vorschub muss zwischen 0 und 31 mm liegen.");

  if (c.rollWidthMm < 25 || c.rollWidthMm > 58) return fail("Rollenbreite muss zwischen 25 und 58 mm liegen.");
  if (c.printWidthMm < 25 || c.printWidthMm > 48) return fail("Druckbreite muss zwischen 25 und 48 mm liegen.");
  if (c.printWidthMm > c.rollWidthMm) return fail("Druckbreite darf nicht groesser als die Rollenbreite sein.");
  if (c.labelHeightMm < 10 || c.labelHeightMm > 250) return fail("Etikettenhoehe muss zwischen 10 und 250 mm liegen.");
  if (c.gapMm > 10) return fail("Etikettenabstand muss zwischen 0 und 10 mm liegen.");
  if (c.mediaMode > 2) return fail("Ungueltiger Medienmodus.");
  if (c.density > 15) return fail("Druckdichte muss zwischen 0 und 15 liegen.");
  if (c.speed < 1 || c.speed > 12) return fail("Druckgeschwindigkeit muss zwischen 1 und 12 liegen.");
  if (c.orientation > 3) return fail("Ungueltige Ausrichtung.");
  if (c.fitMode > 1) return fail("Ungueltiger Einpassungsmodus.");
  if (c.marginMm > 5) return fail("Sicherheitsrand muss zwischen 0 und 5 mm liegen.");
  if (err && errLen) err[0] = '\0';
  return true;
}

labelbuddy::TargetConfig configTarget(const AppConfig& c) {
  labelbuddy::TargetConfig t;
  t.rollWidthMm = c.rollWidthMm;
  t.printWidthMm = c.printWidthMm;
  t.labelHeightMm = c.labelHeightMm;
  t.gapMm = c.gapMm;
  t.mediaMode = c.mediaMode;
  t.density = c.density;
  t.speed = c.speed;
  t.sendMediaSetup = c.sendMediaSetup;
  t.orientation = c.orientation;
  t.fitMode = c.fitMode;
  t.marginMm = c.marginMm;
  return t;
}

bool configLoad() {
  configDefaults(g_config);
  bool legacyNamespace = false;
  s_prefs.begin("labelbuddy", true);
  String json = s_prefs.getString("cfg", "");
  s_prefs.end();
  if (json.length() == 0) {
    // Migration from the former project name (CtLabel-BT2Wifi).
    s_prefs.begin("ctbridge", true);
    json = s_prefs.getString("cfg", "");
    s_prefs.end();
    legacyNamespace = json.length() > 0;
  }
  if (json.length() == 0) return false;

  DynamicJsonDocument doc(2048);
  if (deserializeJson(doc, json)) {
    configDefaults(g_config);
    return false;
  }
  copyString(g_config.wifiSsid, sizeof(g_config.wifiSsid), doc["wifiSsid"] | "");
  copyString(g_config.wifiPass, sizeof(g_config.wifiPass), doc["wifiPass"] | "");
  copyString(g_config.hostname, sizeof(g_config.hostname), doc["hostname"] | "bambutagger-labelbuddy");
  copyString(g_config.qlTape, sizeof(g_config.qlTape), doc["qlTape"] | "50");
  copyString(g_config.btName, sizeof(g_config.btName), doc["btName"] | "CT221B");
  copyString(g_config.btAddr, sizeof(g_config.btAddr), doc["btAddr"] | "");
  g_config.printerType = doc["printerType"] | static_cast<int>(PRINTER_CT221B);
  if (!LABELBUDDY_HAS_CLASSIC_BT) g_config.printerType = PRINTER_CT221B;
  copyString(g_config.bixolonAddr, sizeof(g_config.bixolonAddr), doc["bixolonAddr"] | "");
  copyString(g_config.bixolonPin, sizeof(g_config.bixolonPin), doc["bixolonPin"] | "0000");
  g_config.bixolonChannel = doc["bixolonChannel"] | 0;
  g_config.bixolonFeedMm = doc["bixolonFeedMm"] | 3;
  g_config.rollWidthMm = doc["rollWidthMm"] | 50;
  g_config.printWidthMm = doc["printWidthMm"] | 48;
  g_config.labelHeightMm = doc["labelHeightMm"] | 30;
  g_config.gapMm = doc["gapMm"] | 2;
  g_config.mediaMode = doc["mediaMode"] | 0;
  g_config.density = doc["density"] | 8;
  g_config.speed = doc["speed"] | 3;
  g_config.sendMediaSetup = doc["sendMediaSetup"] | true;
  g_config.orientation = doc["orientation"] | static_cast<int>(labelbuddy::ORIENT_AUTO);
  g_config.fitMode = doc["fitMode"] | 0;
  g_config.marginMm = doc["marginMm"] | 1;

  bool migrate = legacyNamespace;
  if (strcmp(g_config.hostname, "ctlabel-bt2wifi") == 0) {
    // Old default hostname -> new project hostname, unless the user chose a
    // custom name.
    copyString(g_config.hostname, sizeof(g_config.hostname), "bambutagger-labelbuddy");
    migrate = true;
  }

  char err[128];
  if (!configValidate(g_config, err, sizeof(err))) {
    configDefaults(g_config);
    return false;
  }
  if (migrate) configSave();
  return true;
}

bool configSave() {
  DynamicJsonDocument doc(2048);
  doc["v"] = 1;
  doc["wifiSsid"] = g_config.wifiSsid;
  doc["wifiPass"] = g_config.wifiPass;
  doc["hostname"] = g_config.hostname;
  doc["qlTape"] = g_config.qlTape;
  doc["btName"] = g_config.btName;
  doc["btAddr"] = g_config.btAddr;
  doc["printerType"] = g_config.printerType;
  doc["bixolonAddr"] = g_config.bixolonAddr;
  doc["bixolonPin"] = g_config.bixolonPin;
  doc["bixolonChannel"] = g_config.bixolonChannel;
  doc["bixolonFeedMm"] = g_config.bixolonFeedMm;
  doc["rollWidthMm"] = g_config.rollWidthMm;
  doc["printWidthMm"] = g_config.printWidthMm;
  doc["labelHeightMm"] = g_config.labelHeightMm;
  doc["gapMm"] = g_config.gapMm;
  doc["mediaMode"] = g_config.mediaMode;
  doc["density"] = g_config.density;
  doc["speed"] = g_config.speed;
  doc["sendMediaSetup"] = g_config.sendMediaSetup;
  doc["orientation"] = g_config.orientation;
  doc["fitMode"] = g_config.fitMode;
  doc["marginMm"] = g_config.marginMm;
  String out;
  serializeJson(doc, out);
  s_prefs.begin("labelbuddy", false);
  size_t written = s_prefs.putString("cfg", out);
  s_prefs.end();
  return written == out.length();
}

void configErase() {
  s_prefs.begin("labelbuddy", false);
  s_prefs.clear();
  s_prefs.end();
  // Also remove a configuration left behind by the former project name.
  s_prefs.begin("ctbridge", false);
  s_prefs.clear();
  s_prefs.end();
}
