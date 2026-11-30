#pragma once

#include <stdint.h>

#include "indicator.h"
#include "jiggle_mode.h"
#include "mouse.h"

class Jiggler {
public:
  using RandomBetween = long (*)(long minInclusive, long maxExclusive);

  Jiggler(Mouse &mouse, Indicator &indicator, const JiggleMode *modes, uint8_t modeCount, RandomBetween randomBetween);

  JiggleMode mode() const { return mode_; }
  void restoreMode(JiggleMode mode);
  void buttonDown(uint32_t nowMs);
  void buttonUp(uint32_t nowMs);
  void update(uint32_t nowMs);

private:
  bool offers(JiggleMode mode) const;
  void selectMode(JiggleMode mode);
  void click(uint32_t nowMs);
  void togglePairing();
  void resolveClicks(uint32_t nowMs);
  void move();

  Mouse &mouse_;
  Indicator &indicator_;
  const JiggleMode *modes_;
  uint8_t modeCount_;
  RandomBetween randomBetween_;

  JiggleMode mode_ = JiggleMode::OFF;
  bool buttonHeld_ = false;
  uint32_t buttonDownMs_ = 0;
  uint8_t clickCount_ = 0;
  uint32_t lastPressMs_ = 0;
  uint32_t lastMoveMs_ = 0;
  bool moveDue_ = false;
  uint8_t zigzagStep_ = 0;
};
