#pragma once

#include <Arduino.h>
#include <indicator.h>

class LedIndicator : public Indicator {
public:
  LedIndicator(uint8_t pin, uint8_t onLevel);

  void begin() override;
  void show(JiggleMode mode, bool connected, uint32_t nowMs) override;

private:
  uint8_t pin_;
  uint8_t onLevel_;
};
