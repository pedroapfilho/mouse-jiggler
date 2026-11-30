#include "led_indicator.h"

namespace {

const uint32_t DISCONNECTED_PERIOD_MS = 1000;
const uint32_t DISCONNECTED_FLASH_MS = 100;

uint32_t blinkHalfPeriodMs(JiggleMode mode) {
  switch (mode) {
    case JiggleMode::SLOW:
      return 1000;
    case JiggleMode::FAST:
      return 250;
    default:
      return 100;
  }
}

bool isLit(JiggleMode mode, bool connected, uint32_t nowMs) {
  if (mode == JiggleMode::OFF) {
    return false;
  }
  if (!connected) {
    uint32_t flashSlot = (nowMs % DISCONNECTED_PERIOD_MS) / DISCONNECTED_FLASH_MS;
    return flashSlot == 0 || flashSlot == 2;
  }
  return (nowMs / blinkHalfPeriodMs(mode)) % 2 == 0;
}

}

LedIndicator::LedIndicator(uint8_t pin, uint8_t onLevel) : pin_(pin), onLevel_(onLevel) {}

void LedIndicator::begin() {
  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, !onLevel_);
}

void LedIndicator::show(JiggleMode mode, bool connected, uint32_t nowMs) {
  digitalWrite(pin_, isLit(mode, connected, nowMs) ? onLevel_ : !onLevel_);
}
