# 🖱️ BLE Mouse Jiggler

A Bluetooth Low Energy (BLE) mouse jiggler for ESP32-C3 that prevents your computer from going to sleep by simulating subtle mouse movements. Perfect for keeping your system active during presentations, downloads, or monitoring tasks.

## ✨ Features

- **Three Jiggle Modes**:
  - 🟢 **SLOW**: Infrequent large movements (60s intervals, ±50px) - Battery friendly
  - ⚡ **FAST**: Frequent small movements (1s intervals, ±3px) - More natural
  - 🌀 **ZIGZAG**: Continuous scribbly pattern (50ms intervals, ±15px) - Most natural, most active

- **Smart Control**:
  - Simple button interface with multi-click detection
  - Visual LED feedback for mode and connection status
  - Persistent mode memory (remembers last mode after restart)

- **Reliable Operation**:
  - Automatic BLE reconnection on disconnect
  - Proper button debouncing for reliable input
  - Watchdog timer protection
  - Connection keep-alive mechanism

## 🔧 Hardware Requirements

- **Microcontroller**: ESP32-C3 DevKit M-1 (or compatible ESP32-C3 board)
- **Button**: Connected to GPIO 9 (with internal pull-up)
- **LED**: Connected to GPIO 8 (Active-LOW configuration)
- **USB Cable**: For programming and power

### Pin Configuration

| Component | GPIO Pin | Notes |
|-----------|----------|-------|
| Button    | 9        | Active-LOW with internal pull-up |
| LED       | 8        | Active-LOW (LOW = ON, HIGH = OFF) |

## 🚀 Getting Started

### Prerequisites

1. Install [PlatformIO](https://platformio.org/install) (either CLI or IDE extension)
2. Install USB drivers for ESP32-C3 (usually automatic on most systems)

### Build and Upload

1. **Clone or download this repository**

2. **Open the project in PlatformIO**:
   ```bash
   cd mouse-jiggler
   ```

3. **Build the project**:
   ```bash
   pio run
   ```

4. **Run tests** (optional, recommended):
   ```bash
   pio test -e native
   ```

5. **Upload to your ESP32-C3**:
   ```bash
   pio run --target upload
   ```

6. **Monitor serial output** (optional, for debugging):
   ```bash
   pio device monitor
   ```

### First Time Setup

1. Power on the device
2. On your computer, go to Bluetooth settings
3. Look for "Bluetooth Mouse" in available devices
4. Pair and connect

## 📖 Usage

### Button Controls

| Action | Result |
|--------|--------|
| **1 click** | Toggle ON/OFF (defaults to SLOW mode when turning on) |
| **2 clicks** | Switch to FAST mode |
| **3 clicks** | Switch to ZIGZAG mode |

> **Note**: Clicks must be within 500ms to be registered as multi-click

### LED Indicators

| LED Pattern | Meaning |
|-------------|---------|
| **Solid OFF** | Jiggle mode is OFF |
| **Slow blink** (1s) | SLOW mode active and connected |
| **Fast blink** (250ms) | FAST mode active and connected |
| **Very fast blink** (100ms) | ZIGZAG mode active and connected |
| **Double-blink pattern** | Mode is active but BLE disconnected |

### Serial Monitor Output

Connect to the serial monitor at **115200 baud** to see:
- Connection status
- Mode changes
- BLE reconnection attempts
- Startup information

## ⚙️ Configuration

You can customize the jiggle behavior by editing the constants in `src/main.cpp`:

### Jiggle Mode Parameters

```cpp
// SLOW Mode
#define SLOW_INTERVAL 60000   // Time between movements (ms)
#define SLOW_RANGE 50         // Movement range in pixels

// FAST Mode
#define FAST_INTERVAL 1000    // Time between movements (ms)
#define FAST_RANGE 3          // Movement range in pixels

// ZIGZAG Mode
#define ZIGZAG_INTERVAL 50        // Time between movements (ms)
#define ZIGZAG_RANGE 15           // Movement range in pixels
#define ZIGZAG_PHASE_LENGTH 30    // Steps before changing direction
```

### Timing Configuration

```cpp
#define DOUBLE_CLICK_TIME 500     // Multi-click detection window (ms)
#define DEBOUNCE_DELAY 50         // Button debounce time (ms)
#define KEEP_ALIVE_INTERVAL 30000 // BLE keep-alive interval (ms)
```

### Hardware Configuration

```cpp
#define BUTTON_PIN 9  // GPIO pin for button
#define LED_PIN 8     // GPIO pin for LED
```

## 🔋 Battery Life Tips

- Use **SLOW mode** for maximum battery life (60s intervals)
- **FAST mode** provides a good balance between naturalness and power consumption
- **ZIGZAG mode** is most active and will drain battery fastest
- The device will automatically enter low-power mode when jiggling is OFF

## 🧪 Testing

This project includes a comprehensive unit test suite powered by PlatformIO's testing framework.

### Run Tests

```bash
# Run all tests (native - on your computer, no hardware needed)
pio test -e native

# Run tests on the actual ESP32-C3 device (requires device connected)
pio test -e esp32-c3-devkitm-1

# Verbose output
pio test -e native --verbose
```

### Test Coverage

The test suite validates:
- ✅ Mode switching logic (single, double, triple clicks)
- ✅ Movement range validation for all modes
- ✅ LED blink interval calculations
- ✅ Configuration constant validation
- ✅ Edge cases and boundary conditions

### Writing Tests

See [`test/TESTING.md`](test/TESTING.md) for detailed information on:
- How to write new tests
- Test structure and best practices
- Running specific tests
- Debugging failed tests
- Integration testing

**Example test:**
```cpp
void test_slow_mode_movement_range(void) {
    TEST_ASSERT_TRUE(isMovementInRange(50, 50, SLOW));
    TEST_ASSERT_FALSE(isMovementInRange(51, 0, SLOW));
}
```

## 🛠️ Troubleshooting

### Device won't connect via Bluetooth

1. Make sure BLE is enabled on your computer
2. Try removing/unpairing the device and reconnecting
3. Check the LED - double-blink pattern means disconnected
4. Monitor serial output for connection status
5. Try power-cycling the ESP32-C3

### Button not responding

1. Check that button is properly connected to GPIO 9
2. Verify internal pull-up is working (button should be active-LOW)
3. Try increasing `DEBOUNCE_DELAY` if experiencing bouncing
4. Check serial monitor to see if button presses are detected

### LED not working

1. Verify LED is connected to GPIO 8
2. Check LED polarity (this code assumes Active-LOW)
3. If using Active-HIGH LED, invert the logic in `updateLED()` function

### Mouse movements not happening

1. Verify BLE connection is established
2. Check that a jiggle mode is active (LED should be blinking)
3. Monitor serial output to see if movements are being sent
4. Try different modes (some might be more noticeable than others)

## 📁 Project Structure

```
mouse-jiggler/
├── src/
│   └── main.cpp                    # Main application code
├── test/
│   ├── test_mouse_jiggler.cpp      # Unit tests
│   ├── TESTING.md                  # Testing guide
│   └── README                      # PlatformIO test info
├── include/                        # Header files (if any)
├── lib/                            # Custom libraries
├── platformio.ini                  # PlatformIO configuration
└── README.md                       # This file
```

## 🔬 Technical Details

- **Platform**: ESP32-C3 (RISC-V based)
- **Framework**: Arduino
- **BLE Library**: ESP32 BLE Mouse by T-vK
- **Build System**: PlatformIO
- **Language**: C++

## 📝 License

This project is open source. Feel free to modify and use it for your own purposes.

## 🤝 Contributing

Suggestions and improvements are welcome! Feel free to:
- Report bugs
- Suggest new features
- Submit pull requests
- Improve documentation

## ⚠️ Disclaimer

This device is intended for legitimate use cases such as preventing sleep during presentations, monitoring tasks, or media playback. Please respect your organization's policies and use responsibly.

---

**Made with ❤️ for productivity**

