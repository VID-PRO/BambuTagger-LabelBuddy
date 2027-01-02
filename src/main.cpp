// BambuTagger-LabelBuddy
// Bridge: Brother QL-600 network printer (TCP 9100) -> Clabel CT221B (BLE)
// and, on ESP32 boards with Classic Bluetooth, Bixolon SPP-R200II (SPP).

#include <Arduino.h>
#include <driver/rmt.h>
#include <WiFi.h>
#include <math.h>

#include "app_state.h"
#include "bixolon_printer.h"
#include "ble_printer.h"
#include "board.h"
#include "config.h"
#include "network.h"
#include "print_server.h"
#include "web_ui.h"

namespace {

constexpr uint8_t kLedPin = LABELBUDDY_LED_PIN;        // Atom Lite: 27, S3 SuperMini: 48
constexpr uint8_t kButtonPin = LABELBUDDY_BUTTON_PIN;  // Atom Lite: 39, S3 SuperMini: 0 (BOOT)
constexpr uint32_t kLongPressMs = 5000;

bool s_ledReady = false;
uint32_t s_lastLedMs = 0;
uint32_t s_buttonDownMs = 0;
bool s_buttonWasDown = false;
bool s_longPressHandled = false;
uint32_t s_lastBlinkMs = 0;

// WS2812/SK6812 on GPIO27 via a persistent RMT channel. Adafruit_NeoPixel
// installs and uninstalls the RMT driver on every show(), which churned the
// small Bixolon-mode heap every 25 ms; this keeps the driver allocated once.
void IRAM_ATTR ledRmtAdapter(const void* src, rmt_item32_t* dest, size_t srcSize, size_t wantedNum,
                             size_t* translatedSize, size_t* itemNum) {
  if (!src || !dest) {
    *translatedSize = 0;
    *itemNum = 0;
    return;
  }
  // 40 MHz RMT clock (clk_div=2): T0H 400 ns, T0L 850 ns, T1H 800 ns, T1L 450 ns.
  const rmt_item32_t bit0 = {{{16, 1, 34, 0}}};
  const rmt_item32_t bit1 = {{{32, 1, 18, 0}}};
  const uint8_t* psrc = static_cast<const uint8_t*>(src);
  rmt_item32_t* pdest = dest;
  size_t size = 0, num = 0;
  while (size < srcSize && num < wantedNum) {
    for (int i = 0; i < 8; ++i) {
      if (*psrc & (1 << (7 - i))) pdest->val = bit1.val;
      else pdest->val = bit0.val;
      ++num;
      ++pdest;
    }
    ++size;
    ++psrc;
  }
  *translatedSize = size;
  *itemNum = num;
}

void ledShow(uint8_t r, uint8_t g, uint8_t b) {
  if (!s_ledReady) return;
  // Match the previous Adafruit NeoPixel brightness (38/255), GRB order.
  uint8_t data[3] = {static_cast<uint8_t>((g * 38) / 255), static_cast<uint8_t>((r * 38) / 255),
                     static_cast<uint8_t>((b * 38) / 255)};
  if (rmt_write_sample(RMT_CHANNEL_0, data, sizeof(data), true) == ESP_OK) {
    rmt_wait_tx_done(RMT_CHANNEL_0, pdMS_TO_TICKS(20));
  }
}

void ledBegin() {
  rmt_config_t cfg = RMT_DEFAULT_CONFIG_TX(static_cast<gpio_num_t>(kLedPin), RMT_CHANNEL_0);
  cfg.clk_div = 2;
  if (rmt_config(&cfg) != ESP_OK || rmt_driver_install(RMT_CHANNEL_0, 0, 0) != ESP_OK ||
      rmt_translator_init(RMT_CHANNEL_0, ledRmtAdapter) != ESP_OK) {
    logPrintf("Hinweis: RGB-LED konnte nicht initialisiert werden");
    return;
  }
  s_ledReady = true;
  ledShow(0, 0, 0);
}

void ledSet(uint8_t r, uint8_t g, uint8_t b) { ledShow(r, g, b); }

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
  Serial.println(" Board: " LABELBUDDY_BOARD_NAME);
#if LABELBUDDY_HAS_CLASSIC_BT
  Serial.println(" Brother QL-600 (TCP 9100) -> CT221B (BLE) / Bixolon (SPP)");
#else
  Serial.println(" Brother QL-600 (TCP 9100) -> CT221B (BLE)");
#endif
  Serial.println("==============================================");

  stateInit();

  const bool hadConfig = configLoad();
  if (!hadConfig) {
    logPrintf("Keine gueltige Konfiguration gefunden - Standardwerte werden verwendet");
  } else {
    logPrintf("Konfiguration geladen");
  }

  ledBegin();
  pinMode(kButtonPin, INPUT_PULLUP);

  if (LABELBUDDY_HAS_CLASSIC_BT && g_config.printerType == PRINTER_BIXOLON_SPP_R200II) {
    g_bixolon.begin();
  } else {
    g_ble.begin();
  }
  networkBegin();
  webBegin();
  g_printServer.begin();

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
