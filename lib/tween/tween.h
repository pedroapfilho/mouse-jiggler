#pragma once

#include <math.h>
#include <stdint.h>

inline float easeOutQuint(float progress) {
  return 1 - powf(1 - progress, 5);
}

inline float easeInOutQuart(float progress) {
  return progress < 0.5f ? 8 * powf(progress, 4) : 1 - powf(2 - 2 * progress, 4) / 2;
}

class Tween {
public:
  using Easing = float (*)(float progress);

  Tween(int16_t value, uint32_t durationMs, Easing easing)
      : from_(value), to_(value), durationMs_(durationMs), easing_(easing) {}

  void aim(int16_t target, uint32_t nowMs) {
    if (target == to_) {
      return;
    }
    from_ = valueAt(nowMs);
    to_ = target;
    startMs_ = nowMs;
  }

  int16_t valueAt(uint32_t nowMs) {
    uint32_t elapsedMs = nowMs - startMs_;
    if (elapsedMs >= durationMs_) {
      from_ = to_;
    }
    if (from_ == to_) {
      return to_;
    }
    return from_ + lroundf((to_ - from_) * easing_((float)elapsedMs / durationMs_));
  }

private:
  int16_t from_;
  int16_t to_;
  uint32_t durationMs_;
  Easing easing_;
  uint32_t startMs_ = 0;
};
