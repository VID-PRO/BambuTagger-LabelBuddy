// BambuTagger-LabelBuddy
// M5Stack Atom Lite: Brother QL-600 network printer (TCP 9100) -> Clabel CT221B (BLE)

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <math.h>

#include "app_state.h"
#include "ble_printer.h"
#include "config.h"
#include "network.h"
#include "print_server.h"
#include "web_ui.h"

namespace {

constexpr uint8_t kLedPin = 27;     // M5Stack Atom Lite SK6812
constexpr uint8_t kButtonPin = 39;  // M5Stack Atom Lite button (active low)
constexpr uint32_t kLongPressMs = 5000;

Adafruit_NeoPixel s_led(1, kLedPin, NEO_GRB + NEO_KHZ800);
uint32_t s_lastLedMs = 0;
uint32_t s_buttonDownMs = 0;
bool s_buttonWasDown = false;
bool s_longPressHandled = false;
uint32_t s_lastBlinkMs = 0;

void ledSet(uint8_t r, uint8_t g, uint8_t b) {
  s_led.setPixelColor(0, s_led.Color(r, g, b));
  s_led.show();
}

float breath(uint32_t periodMs) {
  const float phase = static_cast<float>(millis() % periodMs) / static_cast<float>(periodMs);
  return 0.15f + 0.85f * (0.5f - 0.5f * cosf(phase * 2.0f * 3.1415926f));
}

void updateLed() {
  const uint32_t now = millis();
  if (now - s_lastLedMs < 25) return;
  s_lastLedMs = now;

  if (s_buttonWasDown && !s_longPressHandled) {
    // While the button is held, flash white as a reset countdown.
    const bool on = ((now - s_buttonDownMs) / 120) % 2 == 0;
    ledSet(on ? 90 : 5, on ? 90 : 5, on ? 90 : 5);
    return;
  }

  const RuntimeState st = stateSnapshot();
  const bool sta = networkStaConnected();
  const bool ap = networkApActive();
  float bri = 1.0f;

  if (ap && !sta) {
    // Configuration / captive portal mode: slow blue-violet pulse.
    bri = breath(2600);
    ledSet(static_cast<uint8_t>(40 * bri), static_cast<uint8_t>(20 * bri), static_cast<uint8_t>(110 * bri));
    return;
  }
  if (st.testBusy || st.testRequested) {
    const bool on = (now / 180) % 2 == 0;
    ledSet(on ? 110 : 25, on ? 20 : 5, on ? 110 : 25);
    return;
  }
  if (st.clientConnected) {
    const bool on = (now / 160) % 2 == 0;
    ledSet(0, on ? 100 : 30, on ? 120 : 35);
    return;
  }
  if (!st.bleConnected) {
    if (st.blePhase == BLE_PHASE_ERROR) {
      const bool on = (now / 500) % 2 == 0;
      ledSet(on ? 70 : 0, 0, 0);
    } else {
      const bool on = (now / 350) % 2 == 0;
      ledSet(on ? 85 : 15, on ? 68 : 12, 0);
    }
    return;
  }
  if (st.ctStatus == 0x04 || st.ctStatus == 0x05 || st.ctStatus == 0x01) {
    const bool on = (now / 260) % 2 == 0;
    ledSet(on ? 95 : 20, on ? 45 : 8, 0);
    return;
  }
  // Ready: calm green breathing.
  bri = breath(3800);
  ledSet(0, static_cast<uint8_t>(105 * bri), static_cast<uint8_t>(32 * bri));
}

void handleButton() {
  const bool down = digitalRead(kButtonPin) == LOW;
  const uint32_t now = millis();
  if (down && !s_buttonWasDown) {
    s_buttonWasDown = true;
    s_buttonDownMs = now;
    s_longPressHandled = false;
  } else if (down && s_buttonWasDown && !s_longPressHandled) {
    if (now - s_buttonDownMs >= kLongPressMs) {
      s_longPressHandled = true;
      logPrintf("Werkseinstellungen werden geladen (Taste 5 s gedrueckt)...");
      for (int i = 0; i < 4; ++i) {
        ledSet(90, 90, 90);
        delay(80);
        ledSet(0, 0, 0);
        delay(80);
      }
      configErase();
      Serial.flush();
      delay(150);
      ESP.restart();
    }
  } else if (!down && s_buttonWasDown) {
    s_buttonWasDown = false;
    if (!s_longPressHandled && now - s_buttonDownMs < 1200) {
      stateLock();
      stateData().reconnectRequested = true;
      stateUnlock();
      logPrintf("Taste: BLE-Verbindung wird neu aufgebaut");
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println();
  Serial.println("==============================================");
  Serial.println(" BambuTagger-LabelBuddy " LABELBUDDY_VERSION);
  Serial.println(" Brother QL-600 (TCP 9100) -> CT221B (BLE)");
  Serial.println("==============================================");

  stateInit();

  const bool hadConfig = configLoad();
  if (!hadConfig) {
    logPrintf("Keine gueltige Konfiguration gefunden - Standardwerte werden verwendet");
  } else {
    logPrintf("Konfiguration geladen");
  }

  s_led.begin();
  s_led.clear();
  s_led.setBrightness(38);
  s_led.show();
  pinMode(kButtonPin, INPUT_PULLUP);

  g_ble.begin();
  networkBegin();
  webBegin();
  g_printServer.begin();

  // Confirm a freshly OTA-updated image once boot + services are up. Without this
  // the Arduino bootloader (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) rolls back to
  // the previous firmware on the next reboot.
  {
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t imgState = ESP_OTA_IMG_UNDEFINED;
    if (running && esp_ota_get_state_partition(running, &imgState) == ESP_OK &&
        imgState == ESP_OTA_IMG_PENDING_VERIFY) {
      const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
      logPrintf("OTA-Image bestaetigt: %s", esp_err_to_name(err));
    }
  }

  logPrintf("Bereit: Heap %u Bytes, QL-Band %s, CT221B-Ziel %ux%u mm", static_cast<unsigned>(ESP.getFreeHeap()),
            g_config.qlTape, g_config.printWidthMm, g_config.labelHeightMm);
}

void loop() {
  webLoop();
  networkLoop();
  handleButton();
  updateLed();
  delay(2);
}
