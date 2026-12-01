#pragma once

#include <stdint.h>

#include "link.h"

class Mouse {
public:
  virtual void begin() = 0;
  virtual Link link() = 0;
  virtual void move(int8_t dx, int8_t dy) = 0;
  virtual void setReachable(bool) {}
  virtual void startPairing() {}
  virtual void stopPairing() {}
};
