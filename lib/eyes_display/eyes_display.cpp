#include "eyes_display.h"

#include <SPI.h>

namespace {

const uint16_t LCD_SHORT_SIDE = 172;
const uint16_t LCD_LONG_SIDE = 320;
const uint8_t LCD_LANDSCAPE_ROTATION = 1;

const int16_t EYE_WIDTH = 90;
const int16_t EYE_OPEN_HEIGHT = 110;
const int16_t EYE_CLOSED_HEIGHT = 12;
const int16_t EYE_GAP = 50;
const int16_t EYE_CORNER_RADIUS = 28;
const int16_t PUPIL_RADIUS = 20;
const int16_t PUPIL_MARGIN = 8;
const int16_t PUPIL_REACH_X = EYE_WIDTH / 2 - PUPIL_RADIUS - PUPIL_MARGIN;
const int16_t PUPIL_REACH_Y = EYE_OPEN_HEIGHT / 2 - PUPIL_RADIUS - PUPIL_MARGIN;
const int16_t CONNECTED_BRIGHTNESS = 255;
const int16_t DISCONNECTED_BRIGHTNESS = 80;
const uint16_t BACKGROUND_COLOR = ST77XX_BLACK;

const uint32_t LID_MS = 200;
const uint32_t BRIGHTNESS_MS = 200;
const uint32_t PUPIL_MS = 250;
const uint32_t BLINK_CLOSED_MS = 120;
const uint32_t BLINK_MIN_INTERVAL_MS = 3000;
const uint32_t BLINK_MAX_INTERVAL_MS = 7000;
const uint32_t PAIRING_GLANCE_MS = 700;

static_assert(2 * EYE_WIDTH + EYE_GAP <= LCD_LONG_SIDE && EYE_OPEN_HEIGHT <= LCD_SHORT_SIDE,
              "both eyes must fit the landscape screen");
static_assert(PUPIL_REACH_X > 0 && PUPIL_REACH_Y > 0, "the pupil must have room to move inside the eye");

}

EyesDisplay::EyesDisplay(const EyesDisplayPins &pins)
    : pins_(pins),
      lcd_(&SPI, pins.cs, pins.dc, pins.rst),
      eye_(EYE_WIDTH, EYE_OPEN_HEIGHT),
      lidHeight_(EYE_CLOSED_HEIGHT, LID_MS, easeOutQuint),
      brightness_(DISCONNECTED_BRIGHTNESS, BRIGHTNESS_MS, easeOutQuint),
      pupilX_(0, PUPIL_MS, easeInOutQuart),
      pupilY_(0, PUPIL_MS, easeInOutQuart),
      drawn_{EYE_CLOSED_HEIGHT, DISCONNECTED_BRIGHTNESS, 0, 0} {}

void EyesDisplay::begin() {
  SPI.begin(pins_.sclk, -1, pins_.mosi, pins_.cs);
  lcd_.init(LCD_SHORT_SIDE, LCD_LONG_SIDE);
  lcd_.setRotation(LCD_LANDSCAPE_ROTATION);
  lcd_.fillScreen(BACKGROUND_COLOR);
  draw(drawn_);

  pinMode(pins_.backlight, OUTPUT);
  digitalWrite(pins_.backlight, HIGH);
}

void EyesDisplay::show(JiggleMode mode, Link link, uint32_t nowMs) {
  bool connected = link == Link::CONNECTED;
  bool pairing = link == Link::PAIRING;
  if (nowMs - lastBlinkMs_ >= blinkIntervalMs_) {
    lastBlinkMs_ = nowMs;
    blinkIntervalMs_ = random(BLINK_MIN_INTERVAL_MS, BLINK_MAX_INTERVAL_MS);
  }
  bool blinking = nowMs - lastBlinkMs_ < BLINK_CLOSED_MS;
  bool open = (pairing || (mode != JiggleMode::OFF && connected)) && !blinking;
  bool glancesLeft = (nowMs / PAIRING_GLANCE_MS) % 2 == 0;
  lidHeight_.aim(open ? EYE_OPEN_HEIGHT : EYE_CLOSED_HEIGHT, nowMs);
  brightness_.aim(connected ? CONNECTED_BRIGHTNESS : DISCONNECTED_BRIGHTNESS, nowMs);
  pupilX_.aim(pairing ? (glancesLeft ? -PUPIL_REACH_X : PUPIL_REACH_X) : gazeX_, nowMs);
  pupilY_.aim(pairing ? 0 : gazeY_, nowMs);

  Frame frame = {lidHeight_.valueAt(nowMs), brightness_.valueAt(nowMs), pupilX_.valueAt(nowMs),
                 pupilY_.valueAt(nowMs)};
  if (frame == drawn_) {
    return;
  }
  draw(frame);
  drawn_ = frame;
}

void EyesDisplay::moved(int8_t dx, int8_t dy) {
  int16_t longestAxis = max(abs(dx), abs(dy));
  if (longestAxis == 0) {
    return;
  }
  gazeX_ = dx * PUPIL_REACH_X / longestAxis;
  gazeY_ = dy * PUPIL_REACH_Y / longestAxis;
}

void EyesDisplay::draw(const Frame &frame) {
  uint16_t color = lcd_.color565(frame.brightness, frame.brightness, frame.brightness);
  int16_t pupilRadius =
    PUPIL_RADIUS * (frame.lidHeight - EYE_CLOSED_HEIGHT) / (EYE_OPEN_HEIGHT - EYE_CLOSED_HEIGHT);

  eye_.fillScreen(BACKGROUND_COLOR);
  eye_.fillRoundRect(0, (EYE_OPEN_HEIGHT - frame.lidHeight) / 2, EYE_WIDTH, frame.lidHeight, EYE_CORNER_RADIUS,
                     color);
  if (pupilRadius > 0) {
    eye_.fillCircle(EYE_WIDTH / 2 + frame.pupilX, EYE_OPEN_HEIGHT / 2 + frame.pupilY, pupilRadius,
                    BACKGROUND_COLOR);
  }

  int16_t leftEyeX = (lcd_.width() - 2 * EYE_WIDTH - EYE_GAP) / 2;
  int16_t top = (lcd_.height() - EYE_OPEN_HEIGHT) / 2;
  for (int16_t eye = 0; eye < 2; eye++) {
    lcd_.drawRGBBitmap(leftEyeX + eye * (EYE_WIDTH + EYE_GAP), top, eye_.getBuffer(), EYE_WIDTH, EYE_OPEN_HEIGHT);
  }
}
