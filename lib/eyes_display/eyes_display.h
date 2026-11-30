#pragma once

#include <Adafruit_ST7789.h>
#include <indicator.h>
#include <tween.h>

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
  void moved(int8_t dx, int8_t dy) override;

private:
  struct Frame {
    int16_t lidHeight;
    int16_t brightness;
    int16_t pupilX;
    int16_t pupilY;

    bool operator==(const Frame &) const = default;
  };

  void draw(const Frame &frame);

  EyesDisplayPins pins_;
  Adafruit_ST7789 lcd_;
  GFXcanvas16 eye_;
  Tween lidHeight_;
  Tween brightness_;
  Tween pupilX_;
  Tween pupilY_;
  int16_t gazeX_ = 0;
  int16_t gazeY_ = 0;
  uint32_t lastBlinkMs_ = 0;
  uint32_t blinkIntervalMs_ = 0;
  Frame drawn_;
};
