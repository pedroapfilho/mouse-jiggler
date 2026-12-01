#pragma once

#include <BLEDevice.h>
#include <mouse.h>

class BleHidMouse : public Mouse, private BLEServerCallbacks {
public:
  BleHidMouse(const char *name, const char *manufacturer);

  void begin() override;
  Link link() override;
  void move(int8_t dx, int8_t dy) override;
  void setReachable(bool reachable) override;
  void startPairing() override;
  void stopPairing() override;

private:
  using BLEServerCallbacks::onConnect;
  using BLEServerCallbacks::onDisconnect;
  void onConnect(BLEServer *server, ble_gap_conn_desc *connection) override;
  void onDisconnect(BLEServer *server, ble_gap_conn_desc *connection) override;
  void advertiseIfNeeded();

  const char *name_;
  const char *manufacturer_;
  BLEServer *server_ = nullptr;
  BLECharacteristic *inputReport_ = nullptr;
  BLEAddress lastComputer_;
  BLEAddress refusedComputer_;
  bool reachable_ = false;
  bool pairing_ = false;
  uint32_t pairingStartMs_ = 0;
};
