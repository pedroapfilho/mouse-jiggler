#include <Arduino.h>
#include <BleMouse.h>
#include <esp_task_wdt.h>
#include <Preferences.h>

// ============================================================================
// HARDWARE CONFIGURATION
// ============================================================================
#define BUTTON_PIN 9
#define LED_PIN 8

// ============================================================================
// TIMING CONFIGURATION
// ============================================================================
#define DOUBLE_CLICK_TIME 500     // Time in ms to detect multi-click
#define DEBOUNCE_DELAY 50         // Button debounce time in ms
#define KEEP_ALIVE_INTERVAL 30000 // BLE keep-alive interval (30 seconds)
#define WDT_TIMEOUT 3             // Watchdog timeout in seconds
#define RECONNECT_DELAY 500       // Delay before BLE reconnection attempt

// ============================================================================
// JIGGLE MODE PARAMETERS (Customize these values)
// ============================================================================
// SLOW Mode - Infrequent large movements (less natural, battery friendly)
#define SLOW_INTERVAL 60000   // 60 seconds between movements
#define SLOW_RANGE 50         // Movement range: ±50 pixels

// FAST Mode - Frequent small movements (more natural)
#define FAST_INTERVAL 1000    // 1 second between movements
#define FAST_RANGE 3          // Movement range: ±3 pixels

// ZIGZAG Mode - Continuous scribbly pattern (most natural, most active)
#define ZIGZAG_INTERVAL 50        // 50ms between movements for smooth motion
#define ZIGZAG_RANGE 15           // Movement range: ±15 pixels
#define ZIGZAG_PHASE_LENGTH 30    // Steps before changing direction

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================
BleMouse bleMouse("Bluetooth Mouse", "E-Corp", 100);
Preferences preferences;

// ============================================================================
// JIGGLE MODES
// ============================================================================
enum JiggleMode { NONE, SLOW, FAST, ZIGZAG };
JiggleMode jiggleMode = NONE;

// ============================================================================
// STATE VARIABLES
// ============================================================================
// Button handling
unsigned long lastButtonPressTime = 0;
unsigned long lastDebounceTime = 0;
int buttonPressCount = 0;
bool buttonLastState = HIGH;
bool lastDebouncedState = HIGH;

// Jiggle timing
unsigned long lastJiggleTime = 0;
unsigned long lastKeepAliveTime = 0;
int zigzagStep = 0;

// Connection tracking
bool wasConnected = false;

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(100); // Allow serial to stabilize
  
  Serial.println("\n========================================");
  Serial.println("🖱️  BLE Mouse Jiggler");
  Serial.println("========================================");
  
  // Initialize random number generator with analog noise for better randomness
  randomSeed(analogRead(0) + analogRead(1));
  
  // Initialize preferences and restore last mode
  preferences.begin("jiggler-prefs", false);
  jiggleMode = (JiggleMode)preferences.getUChar("lastMode", NONE);

  // Configure hardware pins
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // Active-LOW LED: HIGH = OFF

  // Initialize BLE mouse
  bleMouse.begin();
  Serial.println("🔌 BLE initialized and advertising");

  // Display current mode
  if (jiggleMode != NONE) {
    Serial.print("✅ Restored mode: ");
    switch (jiggleMode) {
      case SLOW:   Serial.println("SLOW"); break;
      case FAST:   Serial.println("FAST"); break;
      case ZIGZAG: Serial.println("ZIGZAG"); break;
      default: break;
    }
  } else {
    Serial.println("💤 Mode: OFF");
  }
  
  Serial.println("\nButton Controls:");
  Serial.println("  1 click  = Toggle ON/OFF (defaults to SLOW)");
  Serial.println("  2 clicks = FAST mode");
  Serial.println("  3 clicks = ZIGZAG mode");
  Serial.println("========================================\n");

  // Initialize watchdog timer
  esp_task_wdt_init(WDT_TIMEOUT, true);
  esp_task_wdt_add(NULL);
}

// ============================================================================
// LED FEEDBACK
// ============================================================================
// Updates LED to indicate current mode and connection status
void updateLED() {
  // If not connected, blink rapidly regardless of mode
  if (!bleMouse.isConnected() && jiggleMode != NONE) {
    // Fast double-blink pattern when disconnected but mode is active
    unsigned long pattern = millis() % 1000;
    digitalWrite(LED_PIN, !(pattern < 100 || (pattern >= 200 && pattern < 300)));
    return;
  }
  
  // Normal mode indication when connected or mode is off
  switch (jiggleMode) {
    case SLOW:
      // Slow blink: 1 second ON, 1 second OFF
      digitalWrite(LED_PIN, !((millis() / 1000) % 2));
      break;
    case FAST:
      // Fast blink: 250ms ON, 250ms OFF
      digitalWrite(LED_PIN, !((millis() / 250) % 2));
      break;
    case ZIGZAG:
      // Very fast blink: 100ms ON, 100ms OFF
      digitalWrite(LED_PIN, !((millis() / 100) % 2));
      break;
    case NONE:
    default:
      // Off: Active-LOW LED, so HIGH = OFF
      digitalWrite(LED_PIN, HIGH);
      break;
  }
}

// ============================================================================
// BUTTON HANDLING
// ============================================================================
// Handles button presses with debouncing and multi-click detection
void handleButtonPress() {
  bool reading = digitalRead(BUTTON_PIN);
  unsigned long now = millis();

  // Debouncing: only update state if reading has been stable
  if (reading != buttonLastState) {
    lastDebounceTime = now;
  }

  if ((now - lastDebounceTime) > DEBOUNCE_DELAY) {
    // Reading has been stable for longer than debounce delay
    if (reading != lastDebouncedState) {
      lastDebouncedState = reading;

      // Detect button press (transition from HIGH to LOW)
      if (lastDebouncedState == LOW) {
        if (now - lastButtonPressTime < DOUBLE_CLICK_TIME) {
          buttonPressCount++;
        } else {
          buttonPressCount = 1;
        }
        lastButtonPressTime = now;
      }
    }
  }

  buttonLastState = reading;

  // Process accumulated clicks after timeout
  if (now - lastButtonPressTime > DOUBLE_CLICK_TIME && buttonPressCount > 0) {
    JiggleMode newMode = jiggleMode;

    switch (buttonPressCount) {
      case 1:
        // Toggle ON/OFF (defaults to SLOW when turning on)
        newMode = (jiggleMode != NONE) ? NONE : SLOW;
        break;
      case 2:
        newMode = FAST;
        break;
      case 3:
        newMode = ZIGZAG;
        break;
      default:
        // Handle 4+ clicks as ZIGZAG
        newMode = ZIGZAG;
        break;
    }

    // Update mode if changed
    if (newMode != jiggleMode) {
      jiggleMode = newMode;
      preferences.putUChar("lastMode", jiggleMode);

      // Reset zigzag state when entering that mode
      if (jiggleMode == ZIGZAG) {
        zigzagStep = 0;
      }

      // Log mode change
      Serial.print("Mode changed: ");
      switch (jiggleMode) {
        case NONE:   Serial.println("🛑 OFF"); break;
        case SLOW:   Serial.println("🟢 SLOW (60s intervals)"); break;
        case FAST:   Serial.println("⚡ FAST (1s intervals)"); break;
        case ZIGZAG: Serial.println("🌀 ZIGZAG (continuous scribbly motion)"); break;
      }
    }

    buttonPressCount = 0;
  }
}

// ============================================================================
// BLE CONNECTION MANAGEMENT
// ============================================================================
// Attempts to restart BLE service when connection is lost
void tryReconnectBLE() {
  Serial.println("🔄 Restarting BLE service...");
  bleMouse.end();
  delay(RECONNECT_DELAY);
  bleMouse.begin();
  Serial.println("🔁 BLE service restarted and advertising");
}

// ============================================================================
// MOUSE MOVEMENT LOGIC
// ============================================================================
// Generates and executes mouse movement based on current jiggle mode
void performJiggle() {
  int dx = 0, dy = 0;

  switch (jiggleMode) {
    case SLOW:
      // Random movement in a larger range
      dx = random(-SLOW_RANGE, SLOW_RANGE + 1);
      dy = random(-SLOW_RANGE, SLOW_RANGE + 1);
      break;

    case FAST:
      // Random movement in a smaller range
      dx = random(-FAST_RANGE, FAST_RANGE + 1);
      dy = random(-FAST_RANGE, FAST_RANGE + 1);
      break;

    case ZIGZAG:
      // Directional scribbly pattern that changes every ZIGZAG_PHASE_LENGTH steps
      int directionBias = (zigzagStep / ZIGZAG_PHASE_LENGTH) % 4;
      switch (directionBias) {
        case 0: // Down-Right quadrant
          dx = random(0, ZIGZAG_RANGE + 1);
          dy = random(0, ZIGZAG_RANGE + 1);
          break;
        case 1: // Down-Left quadrant
          dx = random(-ZIGZAG_RANGE, 1);
          dy = random(0, ZIGZAG_RANGE + 1);
          break;
        case 2: // Up-Left quadrant
          dx = random(-ZIGZAG_RANGE, 1);
          dy = random(-ZIGZAG_RANGE, 1);
          break;
        case 3: // Up-Right quadrant
          dx = random(0, ZIGZAG_RANGE + 1);
          dy = random(-ZIGZAG_RANGE, 1);
          break;
      }
      zigzagStep++;
      break;

    default:
      return;
  }

  bleMouse.move(dx, dy);
}

// ============================================================================
// MAIN LOOP
// ============================================================================
void loop() {
  // Reset watchdog timer to prevent system reset
  esp_task_wdt_reset();

  // Handle user input and visual feedback
  handleButtonPress();
  updateLED();

  // Track BLE connection status
  bool connected = bleMouse.isConnected();

  if (connected && !wasConnected) {
    Serial.println("✅ BLE Connected");
    wasConnected = true;
  } else if (!connected && wasConnected) {
    Serial.println("❌ BLE Disconnected");
    wasConnected = false;
    tryReconnectBLE();
    return;
  }

  // Send periodic keep-alive to maintain BLE connection
  if (connected && millis() - lastKeepAliveTime > KEEP_ALIVE_INTERVAL) {
    bleMouse.move(0, 0); // Zero movement to keep connection alive
    lastKeepAliveTime = millis();
  }

  // Perform jiggle movement if mode is active and connected
  if (connected && jiggleMode != NONE) {
    unsigned long now = millis();
    unsigned long interval = 0;

    // Determine interval based on mode
    switch (jiggleMode) {
      case SLOW:   interval = SLOW_INTERVAL;   break;
      case FAST:   interval = FAST_INTERVAL;   break;
      case ZIGZAG: interval = ZIGZAG_INTERVAL; break;
      default:     return;
    }

    // Execute movement when interval has elapsed
    if (now - lastJiggleTime >= interval) {
      performJiggle();
      lastJiggleTime = now;
    }
  }

  // Small delay to prevent excessive CPU usage
  delay(10);
}
