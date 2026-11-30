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
const uint16_t CONNECTED_EYE_COLOR = ST77XX_GREEN;
const uint16_t DISCONNECTED_EYE_COLOR = ST77XX_RED;
const uint16_t BACKGROUND_COLOR = ST77XX_BLACK;

static_assert(2 * EYE_WIDTH + EYE_GAP <= LCD_LONG_SIDE && EYE_OPEN_HEIGHT <= LCD_SHORT_SIDE,
              "both eyes must fit the landscape screen");

}

EyesDisplay::EyesDisplay(const EyesDisplayPins &pins) : pins_(pins), lcd_(&SPI, pins.cs, pins.dc, pins.rst) {}

void EyesDisplay::begin() {
  SPI.begin(pins_.sclk, -1, pins_.mosi, pins_.cs);
  lcd_.init(LCD_SHORT_SIDE, LCD_LONG_SIDE);
  lcd_.setRotation(LCD_LANDSCAPE_ROTATION);
  lcd_.fillScreen(BACKGROUND_COLOR);

  pinMode(pins_.backlight, OUTPUT);
  digitalWrite(pins_.backlight, HIGH);
}

void EyesDisplay::show(JiggleMode mode, bool connected, uint32_t nowMs) {
  bool open = mode != JiggleMode::OFF;
  if (drawn_ && open == open_ && connected == connected_) {
    return;
  }
  draw(open, connected);
  drawn_ = true;
  open_ = open;
  connected_ = connected;
}

void EyesDisplay::draw(bool open, bool connected) {
  uint16_t color = connected ? CONNECTED_EYE_COLOR : DISCONNECTED_EYE_COLOR;
  int16_t height = open ? EYE_OPEN_HEIGHT : EYE_CLOSED_HEIGHT;
  int16_t left = (lcd_.width() - 2 * EYE_WIDTH - EYE_GAP) / 2;
  int16_t top = (lcd_.height() - height) / 2;

  lcd_.fillScreen(BACKGROUND_COLOR);
  lcd_.fillRoundRect(left, top, EYE_WIDTH, height, EYE_CORNER_RADIUS, color);
  lcd_.fillRoundRect(left + EYE_WIDTH + EYE_GAP, top, EYE_WIDTH, height, EYE_CORNER_RADIUS, color);
}
