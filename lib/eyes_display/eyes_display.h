#pragma once

#include <Adafruit_ST7789.h>
#include <indicator.h>

struct EyesDisplayPins {
  int8_t mosi;
  int8_t sclk;
  int8_t cs;
  int8_t dc;
  int8_t rst;
  int8_t backlight;
};

class EyesDisplay : public Indicator {
public:
  explicit EyesDisplay(const EyesDisplayPins &pins);

  void begin() override;
  void show(JiggleMode mode, bool connected, uint32_t nowMs) override;

private:
  void draw(bool open, bool connected);

  EyesDisplayPins pins_;
  Adafruit_ST7789 lcd_;
  bool drawn_ = false;
  bool open_ = false;
  bool connected_ = false;
};
