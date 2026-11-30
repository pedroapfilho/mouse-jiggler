#pragma once

#include <stdint.h>

#include "jiggle_mode.h"

class Indicator {
public:
  virtual void begin() = 0;
  virtual void show(JiggleMode mode, bool connected, uint32_t nowMs) = 0;
  virtual void moved(int8_t, int8_t) {}
};
