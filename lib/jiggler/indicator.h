#pragma once

#include <stdint.h>

#include "jiggle_mode.h"
#include "link.h"

class Indicator {
public:
  virtual void begin() = 0;
  virtual void show(JiggleMode mode, Link link, uint32_t nowMs) = 0;
  virtual void moved(int8_t, int8_t) {}
};
