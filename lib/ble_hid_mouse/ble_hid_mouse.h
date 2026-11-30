#pragma once

#include <BLEDevice.h>
#include <mouse.h>

class BleHidMouse : public Mouse {
public:
  BleHidMouse(const char *name, const char *manufacturer);

  void begin() override;
  bool isConnected() override;
  void move(int8_t dx, int8_t dy) override;

private:
  const char *name_;
  const char *manufacturer_;
  BLEServer *server_ = nullptr;
  BLECharacteristic *inputReport_ = nullptr;
};
