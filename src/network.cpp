#include "network.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "app_state.h"
#include "board.h"
#include "config.h"

namespace {

constexpr const char* kApSsid = "BambuTagger-LabelBuddy";
constexpr const char* kApPass = "987654321";  // same hotspot password as BambuTagger-Gateway
constexpr uint32_t kBootConnectTimeoutMs = 15000;
constexpr uint32_t kLostFallbackDelayMs = 15000;

DNSServer s_dns;
bool s_apActive = false;
bool s_mdnsStarted = false;
bool s_staConfigured = false;
bool s_staWasConnected = false;
uint32_t s_lostSinceMs = 0;

void startMdns() {
  if (s_mdnsStarted) return;
  // Bluedroid Classic + WiFi leave only ~30 KB heap on the Atom Lite; the
  // mDNS responder needs ~6 KB, so skip it in Bixolon mode. The DHCP hostname
  // is still announced and the web UI remains reachable via IP/hostname.
  if (g_config.printerType == PRINTER_BIXOLON_SPP_R200II) return;
  if (!MDNS.begin(g_config.hostname)) {
    logPrintf("mDNS konnte nicht gestartet werden");
    return;
  }
  MDNS.addService("http", "tcp", 80);
  // Raw printing on port 9100 (like a network-attached QL-600).
  MDNS.addService("pdl-datastream", "tcp", 9100);
  MDNS.addServiceTxt("pdl-datastream", "tcp", "ty", "Brother QL-600");
  MDNS.addServiceTxt("pdl-datastream", "tcp", "product",
                     String("(BambuTagger-LabelBuddy ") + LABELBUDDY_BOARD_NAME + " CT221B Bridge)");
  s_mdnsStarted = true;
  logPrintf("mDNS aktiv: http://%s.local (Druckport 9100)", g_config.hostname);
}

void startFallbackAp() {
  if (s_apActive) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(kApSsid, kApPass);
  // Note: WiFi modem sleep must stay enabled while Bluetooth is active. The
  // ESP32 Arduino core aborts in esp_wifi_set_ps(WIFI_PS_NONE) if Wi-Fi and
  // BT coexist. Never call WiFi.setSleep(false) here.
  if (g_config.wifiSsid[0] != '\0') WiFi.begin(g_config.wifiSsid, g_config.wifiPass);
  delay(100);
  const IPAddress ip = WiFi.softAPIP();
  s_dns.stop();
  s_dns.setErrorReplyCode(DNSReplyCode::NoError);
  s_dns.start(53, "*", ip);
  s_apActive = true;
  logPrintf("Konfigurations-AP aktiv: SSID '%s', Passwort '%s', Web http://%s/", kApSsid, kApPass, ip.toString().c_str());
}

}  // namespace

bool networkStaConnected() { return WiFi.status() == WL_CONNECTED; }
bool networkApActive() { return s_apActive; }
IPAddress networkStaIp() { return WiFi.localIP(); }
IPAddress networkApIp() { return WiFi.softAPIP(); }
const char* networkHostname() { return g_config.hostname; }
const char* networkApSsid() { return kApSsid; }
const char* networkApPass() { return kApPass; }

void networkBegin() {
  s_dns.stop();
  s_apActive = false;
  s_mdnsStarted = false;
  s_staConfigured = g_config.wifiSsid[0] != '\0';
  s_staWasConnected = false;
  s_lostSinceMs = 0;

  if (!s_staConfigured) {
    WiFi.setHostname(g_config.hostname);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(kApSsid, kApPass);
    WiFi.softAPsetHostname(g_config.hostname);
    delay(100);
    const IPAddress ip = WiFi.softAPIP();
    s_dns.setErrorReplyCode(DNSReplyCode::NoError);
    s_dns.start(53, "*", ip);
    s_apActive = true;
    logPrintf("Kein WLAN konfiguriert. Konfigurations-AP: SSID '%s', Passwort '%s', Web http://%s/", kApSsid, kApPass,
              ip.toString().c_str());
    return;
  }

  // setHostname() only updates the stored default hostname; WiFi.mode() applies
  // it to the STA netif (and therefore to the DHCP hostname option). Set it
  // BEFORE switching the mode, otherwise DHCP still announces "esp32-xxxxxx".
  WiFi.setHostname(g_config.hostname);
  WiFi.mode(WIFI_STA);
  WiFi.begin(g_config.wifiSsid, g_config.wifiPass);
  logPrintf("Verbinde mit WLAN '%s'...", g_config.wifiSsid);

  const uint32_t start = millis();
  uint32_t lastLog = start;
  while (WiFi.status() != WL_CONNECTED && millis() - start < kBootConnectTimeoutMs) {
    delay(100);
    if (millis() - lastLog >= 5000) {
      lastLog = millis();
      logPrintf("... warte auf WLAN (%d)", static_cast<int>(WiFi.status()));
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    s_staWasConnected = true;
    logPrintf("WLAN verbunden: %s, IP %s, Hostname %s, RSSI %d dBm", WiFi.SSID().c_str(),
              WiFi.localIP().toString().c_str(), WiFi.getHostname(), WiFi.RSSI());
    startMdns();
  } else {
    logPrintf("WLAN '%s' nicht erreichbar - starte Konfigurations-AP", g_config.wifiSsid);
    startFallbackAp();
    s_lostSinceMs = millis();
  }
}

void networkLoop() {
  if (s_apActive) s_dns.processNextRequest();

  if (!s_staConfigured) return;
  const bool connected = WiFi.status() == WL_CONNECTED;
  const uint32_t now = millis();
  if (connected) {
    if (!s_staWasConnected) {
      s_staWasConnected = true;
      logPrintf("WLAN verbunden: %s, IP %s, RSSI %d dBm", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(),
                WiFi.RSSI());
    }
    s_lostSinceMs = 0;
    startMdns();
  } else {
    if (s_staWasConnected) {
      s_staWasConnected = false;
      s_lostSinceMs = now;
      logPrintf("WLAN-Verbindung verloren - versuche erneut");
    }
    if (!s_apActive) {
      if (s_lostSinceMs == 0) s_lostSinceMs = now;
      if (now - s_lostSinceMs >= kLostFallbackDelayMs) startFallbackAp();
    }
  }
}
