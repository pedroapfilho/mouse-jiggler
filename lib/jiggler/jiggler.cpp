#include "jiggler.h"

namespace {

const uint32_t MULTI_CLICK_WINDOW_MS = 500;
const uint32_t LONG_PRESS_MS = 2000;
const uint8_t ZIGZAG_PHASE_LENGTH = 30;
const uint8_t ZIGZAG_PHASES = 4;

struct Profile {
  uint32_t intervalMs;
  int8_t range;
};

const Profile SLOW_PROFILE = {60000, 50};
const Profile FAST_PROFILE = {1000, 3};
const Profile ZIGZAG_PROFILE = {50, 15};
const Profile OFF_PROFILE = {0, 0};

const Profile &profileOf(JiggleMode mode) {
  switch (mode) {
    case JiggleMode::SLOW:
      return SLOW_PROFILE;
    case JiggleMode::FAST:
      return FAST_PROFILE;
    case JiggleMode::ZIGZAG:
      return ZIGZAG_PROFILE;
    default:
      return OFF_PROFILE;
  }
}

}

Jiggler::Jiggler(Mouse &mouse, Indicator &indicator, const JiggleMode *modes, uint8_t modeCount,
                 RandomBetween randomBetween)
    : mouse_(mouse), indicator_(indicator), modes_(modes), modeCount_(modeCount), randomBetween_(randomBetween) {}

void Jiggler::restoreMode(JiggleMode mode) {
  selectMode(offers(mode) ? mode : JiggleMode::OFF);
}

void Jiggler::buttonDown(uint32_t nowMs) {
  buttonHeld_ = true;
  buttonDownMs_ = nowMs;
}

void Jiggler::buttonUp(uint32_t nowMs) {
  if (buttonHeld_) {
    click(nowMs);
  }
  buttonHeld_ = false;
}

void Jiggler::click(uint32_t nowMs) {
  resolveClicks(nowMs);
  if (clickCount_ < UINT8_MAX) {
    clickCount_++;
  }
  lastPressMs_ = nowMs;
}

void Jiggler::update(uint32_t nowMs) {
  if (buttonHeld_ && nowMs - buttonDownMs_ >= LONG_PRESS_MS) {
    buttonHeld_ = false;
    togglePairing();
  }
  resolveClicks(nowMs);

  Link link = mouse_.link();
  bool connected = link == Link::CONNECTED;
  bool intervalElapsed = nowMs - lastMoveMs_ >= profileOf(mode_).intervalMs;
  if (connected && mode_ != JiggleMode::OFF && (moveDue_ || intervalElapsed)) {
    move();
    lastMoveMs_ = nowMs;
    moveDue_ = false;
  }

  indicator_.show(mode_, link, nowMs);
}

bool Jiggler::offers(JiggleMode mode) const {
  for (uint8_t i = 0; i < modeCount_; i++) {
    if (modes_[i] == mode) {
      return true;
    }
  }
  return false;
}

void Jiggler::selectMode(JiggleMode mode) {
  mode_ = mode;
  mouse_.setReachable(mode != JiggleMode::OFF);
  moveDue_ = true;
  zigzagStep_ = 0;
}

void Jiggler::togglePairing() {
  if (mouse_.link() == Link::PAIRING) {
    mouse_.stopPairing();
  } else {
    mouse_.startPairing();
  }
}

void Jiggler::resolveClicks(uint32_t nowMs) {
  bool moreClicksCanFollow = modeCount_ > 1 && nowMs - lastPressMs_ <= MULTI_CLICK_WINDOW_MS;
  if (clickCount_ == 0 || moreClicksCanFollow) {
    return;
  }

  uint8_t position = clickCount_ < modeCount_ ? clickCount_ : modeCount_;
  JiggleMode selected = modes_[position - 1];
  if (clickCount_ == 1 && mode_ == modes_[0]) {
    selected = JiggleMode::OFF;
  }
  clickCount_ = 0;

  if (selected != mode_) {
    selectMode(selected);
  }
}

void Jiggler::move() {
  long range = profileOf(mode_).range;
  long minDx = -range, maxDx = range, minDy = -range, maxDy = range;

  if (mode_ == JiggleMode::ZIGZAG) {
    uint8_t phase = zigzagStep_ / ZIGZAG_PHASE_LENGTH;
    zigzagStep_ = (zigzagStep_ + 1) % (ZIGZAG_PHASES * ZIGZAG_PHASE_LENGTH);

    bool movesRight = phase == 0 || phase == 3;
    bool movesDown = phase < 2;
    minDx = movesRight ? 0 : -range;
    maxDx = movesRight ? range : 0;
    minDy = movesDown ? 0 : -range;
    maxDy = movesDown ? range : 0;
  }

  int8_t dx = randomBetween_(minDx, maxDx + 1);
  int8_t dy = randomBetween_(minDy, maxDy + 1);
  mouse_.move(dx, dy);
  indicator_.moved(dx, dy);
}
