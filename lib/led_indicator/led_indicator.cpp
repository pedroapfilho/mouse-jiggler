#include "led_indicator.h"

namespace {

const uint32_t DISCONNECTED_PERIOD_MS = 1000;
const uint32_t DISCONNECTED_FLASH_MS = 100;
const uint32_t PAIRING_PERIOD_MS = 500;
const uint32_t PAIRING_DARK_MS = 100;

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

bool isLit(JiggleMode mode, Link link, uint32_t nowMs) {
  if (link == Link::PAIRING) {
    return nowMs % PAIRING_PERIOD_MS >= PAIRING_DARK_MS;
  }
  if (mode == JiggleMode::OFF) {
    return false;
  }
  if (link == Link::DISCONNECTED) {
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

void LedIndicator::show(JiggleMode mode, Link link, uint32_t nowMs) {
  digitalWrite(pin_, isLit(mode, link, nowMs) ? onLevel_ : !onLevel_);
}
