#include <Arduino.h>
#include <ble_hid_mouse.h>
#include <eyes_display.h>
#include <jiggler_app.h>
#include <usb_port.h>

#define BUTTON_PIN 9
#define RGB_LED_PIN 8
#define LCD_MOSI_PIN 6
#define LCD_SCLK_PIN 7
#define LCD_CS_PIN 14
#define LCD_DC_PIN 15
#define LCD_RST_PIN 21
#define LCD_BACKLIGHT_PIN 22

const JiggleMode MODES[] = {JiggleMode::SLOW};

BleHidMouse mouse("Bluetooth Mouse", "E-Corp");
EyesDisplay eyes({LCD_MOSI_PIN, LCD_SCLK_PIN, LCD_CS_PIN, LCD_DC_PIN, LCD_RST_PIN, LCD_BACKLIGHT_PIN});
JigglerApp app(BUTTON_PIN, mouse, eyes, MODES, sizeof(MODES) / sizeof(MODES[0]));

void setup() {
  useUsbPortForPowerOnly();
  rgbLedWrite(RGB_LED_PIN, 0, 0, 0);
  app.begin();
}

void loop() {
  app.loop();
}
