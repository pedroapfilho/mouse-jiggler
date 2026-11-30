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
3. On an Apple Silicon Mac, install Rosetta 2 (`softwareupdate --install-rosetta`): PlatformIO ships the pinned compiler as an Intel binary, and without Rosetta the build fails with `Bad CPU type in executable`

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

The number of clicks selects the mode, whatever mode the jiggler is in.

| Clicks | Result |
|--------|--------|
| **1 click** | SLOW mode. If the jiggler is already in SLOW, it turns OFF |
| **2 clicks** | FAST mode |
| **3 or more clicks** | ZIGZAG mode |

Clicks count as one group while each comes within 500ms of the previous one. The mode changes 500ms after the last click and is saved, so the jiggler starts in the same mode the next time it is powered on.

To turn the jiggler off from FAST or ZIGZAG, click once for SLOW, wait for the LED to change to the slow blink, and click once more. Two clicks less than 500ms apart select FAST.

### Checking That It Works

1. Click three times. The pointer scribbles on the connected computer, which shows which computer has the jiggler.
2. Click once. The LED changes to the slow blink: SLOW mode is on and the pointer moves once every 60 seconds.

A dark LED means the jiggler is OFF.

### LED Indicators

| LED Pattern | Meaning |
|-------------|---------|
| **Solid OFF** | Jiggler is OFF and sends no movement, so the computer can go to sleep |
| **Slow blink** (1s) | SLOW mode active and connected |
| **Fast blink** (250ms) | FAST mode active and connected |
| **Very fast blink** (100ms) | ZIGZAG mode active and connected |
| **Double-blink** (two short flashes every second) | A mode is on but no computer is connected, so no movement is sent |

### Connection

- The jiggler moves the pointer only while a computer is connected over Bluetooth.
- When the computer disconnects (sleep, Bluetooth off, out of range), the jiggler starts advertising again after 500ms and a paired computer reconnects on its own. This works for any number of disconnects without restarting the jiggler.
- The jiggler stops advertising while a computer is connected, so it serves one computer at a time. With several paired computers in range, the first one to connect gets it.

### Serial Monitor Output

Connect to the serial monitor at **115200 baud** to see:
- Connection status
- Mode changes
- Advertising restarts after a disconnect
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

### Computer still goes to sleep

1. LED off: the jiggler is OFF. Click once for SLOW mode
2. LED double-blinks: no computer is connected. Check Bluetooth on the computer
3. LED blinks steadily but the pointer does not move on this computer: another paired computer has the connection. Turn Bluetooth off on that computer, or remove the jiggler from its Bluetooth devices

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
- **Framework**: Arduino core 2.0.17 (PlatformIO platform `espressif32` 6.12.0, pinned in `platformio.ini`)
- **BLE Library**: ESP32 BLE Mouse 0.3.1 by T-vK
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

