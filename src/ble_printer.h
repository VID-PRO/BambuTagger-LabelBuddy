#pragma once

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "app_state.h"
#include "config.h"

class BlePrinter {
 public:
  bool begin();
  bool ensureConnected();
  void disconnect();
  bool isConnected();
  uint16_t mtu() const { return mtu_; }

  // Streams a TSPL setup + BITMAP + PRINT sequence to the CT221B.
  bool printBitmap(const labelbuddy::TargetConfig& cfg, uint16_t widthBytes, uint16_t rows,
                   const uint8_t* bitmap, size_t bitmapLen);

  // Sends a CT221B status request; the response arrives via notifications.
  void requestStatus();
  void idlePoll();

  // Releases the NimBLE host and BT controller memory before a large OTA
  // download. BLE stays off until the next reboot.
  void shutdownForOta();

  // NimBLE callbacks (public because the static trampolines need access).
  void handleDisconnect();
  void handleNotify(const uint8_t* data, size_t len);

  static constexpr const char* kServiceUuid = "49535343-fe7d-4ae5-8fa9-9fafd205e455";
  static constexpr const char* kWriteUuid = "49535343-8841-43f4-a8d4-ecbe34729bb3";
  static constexpr const char* kNotifyUuid = "49535343-1e4d-4bd9-ba61-23c647249616";
  static constexpr const char* kAltUuid = "49535343-aca3-481c-91ec-d85e28a60318";

 private:
  class ClientCallbacks : public NimBLEClientCallbacks {
   public:
    explicit ClientCallbacks(BlePrinter* owner) : owner_(owner) {}
    void onConnect(NimBLEClient* pClient) override;
    void onDisconnect(NimBLEClient* pClient) override;

   private:
    BlePrinter* owner_;
  };

  bool scanAndConnect();
  bool setupConnection(NimBLEAddress addr, int rssi, const char* name, const char* source);
  void dropClient();
  bool writeChunks(const uint8_t* data, size_t len);
  bool writeSmall(const uint8_t* data, size_t len);
  void updateStateFromFrame(const uint8_t frame[9]);

  static void notifyTrampoline(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool isNotify);

  NimBLEClient* client_ = nullptr;
  NimBLERemoteCharacteristic* writeChar_ = nullptr;
  NimBLERemoteCharacteristic* notifyChar_ = nullptr;
  ClientCallbacks callbacks_{this};
  bool connected_ = false;
  bool handshakeDone_ = false;
  uint16_t mtu_ = 23;
  uint32_t lastStatusPollMs_ = 0;
  uint8_t notifyBuf_[40] = {0};
  size_t notifyLen_ = 0;
};

extern BlePrinter g_ble;
