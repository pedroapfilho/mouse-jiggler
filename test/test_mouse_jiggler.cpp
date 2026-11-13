#ifdef UNIT_TEST
    // Native testing on computer - no Arduino
    #include <unity.h>
    #include <stdint.h>
    #include <stdlib.h>
    #include <math.h>
    
    // Mock Arduino functions for native testing
    #define abs(x) ((x) < 0 ? -(x) : (x))
#else
    // Embedded testing on ESP32
    #include <Arduino.h>
    #include <unity.h>
#endif

// ============================================================================
// TEST CONFIGURATION
// ============================================================================
// Mock values for testing without actual hardware
#define TEST_BUTTON_PIN 9
#define TEST_LED_PIN 8

// Include timing constants from main
#define DOUBLE_CLICK_TIME 500
#define DEBOUNCE_DELAY 50
#define SLOW_RANGE 50
#define FAST_RANGE 3
#define ZIGZAG_RANGE 15
#define ZIGZAG_PHASE_LENGTH 30

// Jiggle modes enum
enum JiggleMode { NONE, SLOW, FAST, ZIGZAG };

// ============================================================================
// HELPER FUNCTIONS TO TEST
// ============================================================================

// Function to calculate movement range based on mode
bool isMovementInRange(int dx, int dy, JiggleMode mode) {
    int maxRange = 0;
    
    switch (mode) {
        case SLOW:
            maxRange = SLOW_RANGE;
            break;
        case FAST:
            maxRange = FAST_RANGE;
            break;
        case ZIGZAG:
            maxRange = ZIGZAG_RANGE;
            break;
        default:
            return false;
    }
    
    return (abs(dx) <= maxRange && abs(dy) <= maxRange);
}

// Function to determine next mode based on click count
JiggleMode getNextMode(int clickCount, JiggleMode currentMode) {
    switch (clickCount) {
        case 1:
            return (currentMode == SLOW) ? NONE : SLOW;
        case 2:
            return FAST;
        case 3:
            return ZIGZAG;
        default:
            return ZIGZAG; // 4+ clicks default to ZIGZAG
    }
}

// Function to calculate LED blink interval based on mode
unsigned long getLEDBlinkInterval(JiggleMode mode) {
    switch (mode) {
        case SLOW:   return 1000;
        case FAST:   return 250;
        case ZIGZAG: return 100;
        case NONE:
        default:     return 0;
    }
}

// ============================================================================
// UNIT TESTS
// ============================================================================

// Test: Mode switching logic
void test_mode_switching_single_click_from_none(void) {
    JiggleMode current = NONE;
    JiggleMode next = getNextMode(1, current);
    TEST_ASSERT_EQUAL(SLOW, next);
}

void test_mode_switching_single_click_from_slow(void) {
    TEST_ASSERT_EQUAL(NONE, getNextMode(1, SLOW));
}

void test_mode_switching_single_click_from_fast_or_zigzag(void) {
    TEST_ASSERT_EQUAL(SLOW, getNextMode(1, FAST));
    TEST_ASSERT_EQUAL(SLOW, getNextMode(1, ZIGZAG));
}

void test_mode_switching_double_click(void) {
    JiggleMode current = NONE;
    JiggleMode next = getNextMode(2, current);
    TEST_ASSERT_EQUAL(FAST, next);
}

void test_mode_switching_triple_click(void) {
    JiggleMode current = NONE;
    JiggleMode next = getNextMode(3, current);
    TEST_ASSERT_EQUAL(ZIGZAG, next);
}

void test_mode_switching_many_clicks(void) {
    JiggleMode current = NONE;
    JiggleMode next = getNextMode(5, current);
    TEST_ASSERT_EQUAL(ZIGZAG, next);
}

// Test: Movement range validation
void test_slow_mode_movement_range(void) {
    // Test maximum values
    TEST_ASSERT_TRUE(isMovementInRange(SLOW_RANGE, SLOW_RANGE, SLOW));
    TEST_ASSERT_TRUE(isMovementInRange(-SLOW_RANGE, -SLOW_RANGE, SLOW));
    
    // Test out of range
    TEST_ASSERT_FALSE(isMovementInRange(SLOW_RANGE + 1, 0, SLOW));
    TEST_ASSERT_FALSE(isMovementInRange(0, SLOW_RANGE + 1, SLOW));
}

void test_fast_mode_movement_range(void) {
    // Test maximum values
    TEST_ASSERT_TRUE(isMovementInRange(FAST_RANGE, FAST_RANGE, FAST));
    TEST_ASSERT_TRUE(isMovementInRange(-FAST_RANGE, -FAST_RANGE, FAST));
    
    // Test out of range
    TEST_ASSERT_FALSE(isMovementInRange(FAST_RANGE + 1, 0, FAST));
    TEST_ASSERT_FALSE(isMovementInRange(0, FAST_RANGE + 1, FAST));
}

void test_zigzag_mode_movement_range(void) {
    // Test maximum values
    TEST_ASSERT_TRUE(isMovementInRange(ZIGZAG_RANGE, ZIGZAG_RANGE, ZIGZAG));
    TEST_ASSERT_TRUE(isMovementInRange(-ZIGZAG_RANGE, -ZIGZAG_RANGE, ZIGZAG));
    
    // Test out of range
    TEST_ASSERT_FALSE(isMovementInRange(ZIGZAG_RANGE + 1, 0, ZIGZAG));
    TEST_ASSERT_FALSE(isMovementInRange(0, ZIGZAG_RANGE + 1, ZIGZAG));
}

void test_none_mode_returns_false(void) {
    TEST_ASSERT_FALSE(isMovementInRange(0, 0, NONE));
}

// Test: LED blink intervals
void test_led_blink_interval_slow(void) {
    TEST_ASSERT_EQUAL(1000, getLEDBlinkInterval(SLOW));
}

void test_led_blink_interval_fast(void) {
    TEST_ASSERT_EQUAL(250, getLEDBlinkInterval(FAST));
}

void test_led_blink_interval_zigzag(void) {
    TEST_ASSERT_EQUAL(100, getLEDBlinkInterval(ZIGZAG));
}

void test_led_blink_interval_none(void) {
    TEST_ASSERT_EQUAL(0, getLEDBlinkInterval(NONE));
}

// Test: Configuration constants
void test_timing_constants(void) {
    TEST_ASSERT_EQUAL(500, DOUBLE_CLICK_TIME);
    TEST_ASSERT_EQUAL(50, DEBOUNCE_DELAY);
    TEST_ASSERT_TRUE(DEBOUNCE_DELAY < DOUBLE_CLICK_TIME);
}

void test_range_constants(void) {
    TEST_ASSERT_EQUAL(50, SLOW_RANGE);
    TEST_ASSERT_EQUAL(3, FAST_RANGE);
    TEST_ASSERT_EQUAL(15, ZIGZAG_RANGE);
    
    // Verify ranges are positive
    TEST_ASSERT_TRUE(SLOW_RANGE > 0);
    TEST_ASSERT_TRUE(FAST_RANGE > 0);
    TEST_ASSERT_TRUE(ZIGZAG_RANGE > 0);
    
    // Verify range relationships
    TEST_ASSERT_TRUE(SLOW_RANGE > FAST_RANGE);
    TEST_ASSERT_TRUE(SLOW_RANGE > ZIGZAG_RANGE);
}

void test_zigzag_phase_length(void) {
    TEST_ASSERT_EQUAL(30, ZIGZAG_PHASE_LENGTH);
    TEST_ASSERT_TRUE(ZIGZAG_PHASE_LENGTH > 0);
}

// ============================================================================
// TEST RUNNER
// ============================================================================

void runAllTests() {
    UNITY_BEGIN();
    
    // Mode switching tests
    RUN_TEST(test_mode_switching_single_click_from_none);
    RUN_TEST(test_mode_switching_single_click_from_slow);
    RUN_TEST(test_mode_switching_single_click_from_fast_or_zigzag);
    RUN_TEST(test_mode_switching_double_click);
    RUN_TEST(test_mode_switching_triple_click);
    RUN_TEST(test_mode_switching_many_clicks);
    
    // Movement range tests
    RUN_TEST(test_slow_mode_movement_range);
    RUN_TEST(test_fast_mode_movement_range);
    RUN_TEST(test_zigzag_mode_movement_range);
    RUN_TEST(test_none_mode_returns_false);
    
    // LED tests
    RUN_TEST(test_led_blink_interval_slow);
    RUN_TEST(test_led_blink_interval_fast);
    RUN_TEST(test_led_blink_interval_zigzag);
    RUN_TEST(test_led_blink_interval_none);
    
    // Configuration tests
    RUN_TEST(test_timing_constants);
    RUN_TEST(test_range_constants);
    RUN_TEST(test_zigzag_phase_length);
    
    UNITY_END();
}

#ifdef UNIT_TEST
// Native testing (runs on computer)
int main(int argc, char **argv) {
    runAllTests();
    return 0;
}
#else
// Embedded testing (runs on ESP32)
void setup() {
    delay(2000); // Wait for serial connection
    runAllTests();
}

void loop() {
    // Nothing to do here
}
#endif

