#include <jiggler.h>
#include <unity.h>

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace {

const uint32_t MULTI_CLICK_WINDOW_MS = 500;
const uint32_t SLOW_INTERVAL_MS = 60000;
const int8_t SLOW_RANGE = 50;
const int8_t ZIGZAG_RANGE = 15;
const uint8_t ZIGZAG_PHASE_LENGTH = 30;

const JiggleMode ALL_MODES[] = {JiggleMode::SLOW, JiggleMode::FAST, JiggleMode::ZIGZAG};
const JiggleMode ONLY_SLOW[] = {JiggleMode::SLOW};

struct FakeMouse : Mouse {
  bool connected = true;
  int moves = 0;
  int8_t lastDx = 0;
  int8_t lastDy = 0;

  void begin() override {}
  bool isConnected() override { return connected; }
  void move(int8_t dx, int8_t dy) override {
    moves++;
    lastDx = dx;
    lastDy = dy;
  }
};

struct FakeIndicator : Indicator {
  JiggleMode mode = JiggleMode::OFF;
  bool connected = false;

  void begin() override {}
  void show(JiggleMode shownMode, bool shownConnected, uint32_t) override {
    mode = shownMode;
    connected = shownConnected;
  }
};

long lowestOf(long minInclusive, long) {
  return minInclusive;
}

long highestOf(long, long maxExclusive) {
  return maxExclusive - 1;
}

struct Rig {
  FakeMouse mouse;
  FakeIndicator indicator;
  Jiggler jiggler;
  uint32_t now = 0;

  Rig(const JiggleMode *modes, uint8_t modeCount, Jiggler::RandomBetween randomBetween = lowestOf)
      : jiggler(mouse, indicator, modes, modeCount, randomBetween) {}

  void click(int times) {
    for (int i = 0; i < times; i++) {
      now += 100;
      jiggler.press(now);
      jiggler.update(now);
    }
    now += MULTI_CLICK_WINDOW_MS + 1;
    jiggler.update(now);
  }

  void advance(uint32_t ms) {
    now += ms;
    jiggler.update(now);
  }
};

void assertMode(JiggleMode expected, const Rig &rig) {
  TEST_ASSERT_EQUAL_UINT8((uint8_t)expected, (uint8_t)rig.jiggler.mode());
}

}

void setUp() {}
void tearDown() {}

void test_single_click_turns_slow_on_and_off() {
  Rig rig(ALL_MODES, 3);
  rig.click(1);
  assertMode(JiggleMode::SLOW, rig);
  rig.click(1);
  assertMode(JiggleMode::OFF, rig);
}

void test_single_click_from_another_mode_selects_slow() {
  Rig rig(ALL_MODES, 3);
  rig.click(2);
  rig.click(1);
  assertMode(JiggleMode::SLOW, rig);
  rig.click(3);
  rig.click(1);
  assertMode(JiggleMode::SLOW, rig);
}

void test_click_count_selects_the_mode_at_that_position() {
  Rig rig(ALL_MODES, 3);
  rig.click(2);
  assertMode(JiggleMode::FAST, rig);
  rig.click(3);
  assertMode(JiggleMode::ZIGZAG, rig);
}

void test_extra_clicks_select_the_last_mode() {
  Rig rig(ALL_MODES, 3);
  rig.click(5);
  assertMode(JiggleMode::ZIGZAG, rig);
}

void test_selection_waits_for_the_multi_click_window() {
  Rig rig(ALL_MODES, 3);
  rig.jiggler.press(rig.now);
  rig.advance(MULTI_CLICK_WINDOW_MS);
  assertMode(JiggleMode::OFF, rig);
  rig.advance(1);
  assertMode(JiggleMode::SLOW, rig);
}

void test_single_mode_device_toggles_on_every_press_without_waiting() {
  Rig rig(ONLY_SLOW, 1);
  rig.jiggler.press(rig.now);
  rig.advance(0);
  assertMode(JiggleMode::SLOW, rig);
  rig.jiggler.press(rig.now);
  rig.advance(0);
  assertMode(JiggleMode::OFF, rig);
  rig.jiggler.press(rig.now);
  rig.jiggler.press(rig.now);
  rig.advance(0);
  assertMode(JiggleMode::OFF, rig);
}

void test_moves_when_a_mode_is_selected_then_once_per_interval() {
  Rig rig(ONLY_SLOW, 1);
  rig.jiggler.press(rig.now);
  rig.advance(0);
  TEST_ASSERT_EQUAL(1, rig.mouse.moves);
  rig.advance(SLOW_INTERVAL_MS - 1);
  TEST_ASSERT_EQUAL(1, rig.mouse.moves);
  rig.advance(1);
  TEST_ASSERT_EQUAL(2, rig.mouse.moves);
}

void test_does_not_move_while_off() {
  Rig rig(ALL_MODES, 3);
  rig.advance(SLOW_INTERVAL_MS * 2);
  TEST_ASSERT_EQUAL(0, rig.mouse.moves);
}

void test_waits_for_a_connection_before_moving() {
  Rig rig(ONLY_SLOW, 1);
  rig.mouse.connected = false;
  rig.jiggler.press(rig.now);
  rig.advance(SLOW_INTERVAL_MS * 2);
  TEST_ASSERT_EQUAL(0, rig.mouse.moves);
  rig.mouse.connected = true;
  rig.advance(10);
  TEST_ASSERT_EQUAL(1, rig.mouse.moves);
}

void test_slow_moves_span_the_whole_range() {
  Rig lowest(ONLY_SLOW, 1, lowestOf);
  lowest.jiggler.press(0);
  lowest.advance(0);
  TEST_ASSERT_EQUAL_INT8(-SLOW_RANGE, lowest.mouse.lastDx);
  TEST_ASSERT_EQUAL_INT8(-SLOW_RANGE, lowest.mouse.lastDy);

  Rig highest(ONLY_SLOW, 1, highestOf);
  highest.jiggler.press(0);
  highest.advance(0);
  TEST_ASSERT_EQUAL_INT8(SLOW_RANGE, highest.mouse.lastDx);
  TEST_ASSERT_EQUAL_INT8(SLOW_RANGE, highest.mouse.lastDy);
}

void test_zigzag_turns_through_four_directions() {
  const int8_t expected[4][2] = {
    {ZIGZAG_RANGE, ZIGZAG_RANGE}, {0, ZIGZAG_RANGE}, {0, 0}, {ZIGZAG_RANGE, 0}};
  Rig rig(ALL_MODES, 3, highestOf);
  rig.click(3);

  for (int phase = 0; phase < 8; phase++) {
    TEST_ASSERT_EQUAL_INT8(expected[phase % 4][0], rig.mouse.lastDx);
    TEST_ASSERT_EQUAL_INT8(expected[phase % 4][1], rig.mouse.lastDy);
    for (int step = 0; step < ZIGZAG_PHASE_LENGTH; step++) {
      rig.advance(50);
    }
  }
}

void test_restores_an_offered_mode_and_rejects_any_other() {
  Rig offered(ALL_MODES, 3);
  offered.jiggler.restoreMode(JiggleMode::FAST);
  assertMode(JiggleMode::FAST, offered);

  Rig notOffered(ONLY_SLOW, 1);
  notOffered.jiggler.restoreMode(JiggleMode::ZIGZAG);
  assertMode(JiggleMode::OFF, notOffered);
  notOffered.jiggler.restoreMode((JiggleMode)200);
  assertMode(JiggleMode::OFF, notOffered);
}

void test_indicator_shows_mode_and_connection() {
  Rig rig(ONLY_SLOW, 1);
  rig.mouse.connected = false;
  rig.jiggler.press(rig.now);
  rig.advance(0);
  TEST_ASSERT_EQUAL_UINT8((uint8_t)JiggleMode::SLOW, (uint8_t)rig.indicator.mode);
  TEST_ASSERT_FALSE(rig.indicator.connected);
  rig.mouse.connected = true;
  rig.advance(10);
  TEST_ASSERT_TRUE(rig.indicator.connected);
}

int runAllTests() {
  UNITY_BEGIN();
  RUN_TEST(test_single_click_turns_slow_on_and_off);
  RUN_TEST(test_single_click_from_another_mode_selects_slow);
  RUN_TEST(test_click_count_selects_the_mode_at_that_position);
  RUN_TEST(test_extra_clicks_select_the_last_mode);
  RUN_TEST(test_selection_waits_for_the_multi_click_window);
  RUN_TEST(test_single_mode_device_toggles_on_every_press_without_waiting);
  RUN_TEST(test_moves_when_a_mode_is_selected_then_once_per_interval);
  RUN_TEST(test_does_not_move_while_off);
  RUN_TEST(test_waits_for_a_connection_before_moving);
  RUN_TEST(test_slow_moves_span_the_whole_range);
  RUN_TEST(test_zigzag_turns_through_four_directions);
  RUN_TEST(test_restores_an_offered_mode_and_rejects_any_other);
  RUN_TEST(test_indicator_shows_mode_and_connection);
  return UNITY_END();
}

#ifdef ARDUINO
void setup() {
  delay(2000);
  runAllTests();
}

void loop() {}
#else
int main() {
  return runAllTests();
}
#endif
