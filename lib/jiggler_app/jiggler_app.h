#pragma once

#include <Arduino.h>
#include <Bounce2.h>
#include <Preferences.h>
#include <jiggler.h>

class JigglerApp {
public:
  JigglerApp(uint8_t buttonPin, Mouse &mouse, Indicator &indicator, const JiggleMode *modes, uint8_t modeCount);

  void begin();
  void loop();

private:
  void logMode();

  uint8_t buttonPin_;
  Mouse &mouse_;
  Indicator &indicator_;
  Jiggler jiggler_;
  Bounce2::Button button_;
  Preferences preferences_;
  Link lastLink_ = Link::DISCONNECTED;
};
