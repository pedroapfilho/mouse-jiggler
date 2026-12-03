#include <Arduino.h>
#include <ble_hid_mouse.h>
#include <jiggler_app.h>
#include <led_indicator.h>
#include <usb_port.h>

#define BUTTON_PIN 9
#define LED_PIN 8
#define LED_ON_LEVEL LOW

const JiggleMode MODES[] = {JiggleMode::SLOW, JiggleMode::FAST, JiggleMode::ZIGZAG};

BleHidMouse mouse("Bluetooth Mouse", "E-Corp");
LedIndicator led(LED_PIN, LED_ON_LEVEL);
JigglerApp app(BUTTON_PIN, mouse, led, MODES, sizeof(MODES) / sizeof(MODES[0]));

void setup() {
  useUsbPortForPowerOnly();
  app.begin();
}

void loop() {
  app.loop();
}
