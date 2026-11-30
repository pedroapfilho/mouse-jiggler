#include "jiggler_app.h"

namespace {

const uint32_t SERIAL_BAUD = 115200;
const uint16_t DEBOUNCE_MS = 50;
const uint32_t LOOP_DELAY_MS = 10;
const char *const PREFERENCES_NAMESPACE = "jiggler-prefs";
const char *const MODE_KEY = "lastMode";
const char *const MODE_NAMES[] = {"OFF", "SLOW", "FAST", "ZIGZAG"};
const char *const LINK_NAMES[] = {"disconnected", "pairing", "connected"};

}

JigglerApp::JigglerApp(uint8_t buttonPin, Mouse &mouse, Indicator &indicator, const JiggleMode *modes,
                       uint8_t modeCount)
    : buttonPin_(buttonPin), mouse_(mouse), indicator_(indicator), jiggler_(mouse, indicator, modes, modeCount, random) {}

void JigglerApp::begin() {
  Serial.begin(SERIAL_BAUD);

  button_.attach(buttonPin_, INPUT_PULLUP);
  button_.interval(DEBOUNCE_MS);
  button_.setPressedState(LOW);

  indicator_.begin();
  mouse_.begin();

  preferences_.begin(PREFERENCES_NAMESPACE, false);
  jiggler_.restoreMode((JiggleMode)preferences_.getUChar(MODE_KEY, (uint8_t)JiggleMode::OFF));
  logMode();

  enableLoopWDT();
}

void JigglerApp::loop() {
  uint32_t now = millis();

  button_.update();
  if (button_.pressed()) {
    jiggler_.buttonDown(now);
  }
  if (button_.released()) {
    jiggler_.buttonUp(now);
  }

  JiggleMode previousMode = jiggler_.mode();
  jiggler_.update(now);
  if (jiggler_.mode() != previousMode) {
    preferences_.putUChar(MODE_KEY, (uint8_t)jiggler_.mode());
    logMode();
  }

  Link link = mouse_.link();
  if (link != lastLink_) {
    lastLink_ = link;
    Serial.printf("Mouse %s\n", LINK_NAMES[(uint8_t)link]);
  }

  delay(LOOP_DELAY_MS);
}

void JigglerApp::logMode() {
  Serial.printf("Mode: %s\n", MODE_NAMES[(uint8_t)jiggler_.mode()]);
}
