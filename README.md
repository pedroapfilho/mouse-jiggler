# BLE Mouse Jiggler

Firmware that turns an ESP32 board into a Bluetooth mouse which moves the pointer on its own, so the connected computer stays awake. One jiggler core runs on every supported board; each board adds its own mouse transport and indicator.

## Devices

| Device | PlatformIO environment | Indicator | Modes | Bluetooth name |
|--------|------------------------|-----------|-------|----------------|
| ESP32-C3 DevKitM-1 | `esp32-c3-devkitm-1` | LED on GPIO 8 (active-LOW) | SLOW, FAST, ZIGZAG | Bluetooth Mouse |
| Waveshare ESP32-C6-LCD-1.47 | `esp32-c6-lcd-1-47` | Eyes on the 172×320 LCD | SLOW (on/off) | Bluetooth Mouse |

Both boards use their BOOT button on GPIO 9.

## Modes

| Mode | Movement |
|------|----------|
| SLOW | Random move within ±50 px every 60 s |
| FAST | Random move within ±3 px every 1 s |
| ZIGZAG | Move within ±15 px every 50 ms, turning to the next of four diagonal directions every 30 moves |
| OFF | No movement and no Bluetooth advertising, so the computer can go to sleep and stay asleep |

The pointer moves once as soon as a mode is selected, then at the mode's interval. The mode is saved, so the jiggler starts in the same mode the next time it is powered on.

## ESP32-C3 DevKitM-1

The number of clicks selects the mode, whatever mode the jiggler is in.

| Clicks | Result |
|--------|--------|
| 1 | SLOW. If the jiggler is already in SLOW, it turns OFF |
| 2 | FAST |
| 3 or more | ZIGZAG |

Clicks count as one group while each comes within 500 ms of the previous one. The mode changes 500 ms after the last click.

| LED pattern | Meaning |
|-------------|---------|
| Off | Jiggler is OFF |
| Slow blink (1 s) | SLOW, connected |
| Fast blink (250 ms) | FAST, connected |
| Very fast blink (100 ms) | ZIGZAG, connected |
| Two short flashes every second | A mode is on but no computer is connected, so no movement is sent |
| On with a short dark blip twice a second | Pairing: waiting for another computer |

## Waveshare ESP32-C6-LCD-1.47

Each press of BOOT switches the jiggler on or off.

| Screen | Meaning |
|--------|---------|
| Open white eyes | Jiggler is on (SLOW) and a computer is connected. The pupils look in the direction of the last pointer movement |
| Closed white eyes | Jiggler is off, a computer is connected |
| Closed dim grey eyes | No computer is connected, so no movement is sent |
| Closed eyes pulsing between grey and white | Pairing: waiting for another computer |

The eyes open only while a computer is connected. While none is, they stay closed and grey whether the jiggler is on or off. BOOT still switches it, and the eyes open as soon as a computer connects to a jiggler that is on.

Changes are animated: the lids open and close, the pupils glide to the new direction, and white fades to grey.

Open eyes blink every 3 to 7 seconds. The blink is drawn by the main loop, so eyes that keep blinking show the firmware is running.

| Signal | GPIO |
|--------|------|
| LCD MOSI | 6 |
| LCD SCLK | 7 |
| LCD CS | 14 |
| LCD DC | 15 |
| LCD RST | 21 |
| LCD backlight | 22 |
| RGB LED (kept off) | 8 |

The USB-C port of the ESP32-C6 is a fixed-function serial and JTAG port. It cannot act as a USB mouse, so this board connects over Bluetooth.

## Connection

- Pair once: switch the jiggler on, open the computer's Bluetooth settings and connect to the board's Bluetooth name.
- The jiggler moves the pointer only while a computer is connected.
- While a mode is on, the board advertises after a disconnect (sleep, Bluetooth off, out of range) and a paired computer reconnects on its own. This can wake a computer that was put to sleep.
- While the jiggler is OFF the board does not advertise. A computer that goes to sleep is not woken, and nothing reconnects until the jiggler is switched on again.
- The board stops advertising while a computer is connected, so it serves one computer at a time. With several paired computers in range, the first one to connect gets it.

### Switching to another computer

Hold BOOT for 2 seconds to start pairing. The board disconnects from its computer and refuses that computer while pairing lasts, so another one can take the connection: a computer that is already paired connects on its own, and a new one can be paired from its Bluetooth settings.

Pairing ends when another computer connects, after 2 minutes, or when BOOT is held for 2 seconds again. After that the computer that was left can connect again, if the jiggler is on. A hold does not change the mode, and it works while the jiggler is OFF.

## USB port

The USB port only powers the board. The firmware switches the port's data lines off as soon as it starts, so the computer sees no USB device and does not ask to allow one. The chip's own boot code still shows a USB serial device for a moment after power-up, before the firmware runs.

## Build and flash

Install [PlatformIO](https://platformio.org/install). The running firmware keeps USB data off, so put the board in download mode first: hold BOOT, press RESET, release BOOT (or plug the board in with BOOT held). Then pick the environment of your board:

```bash
pio run -e esp32-c6-lcd-1-47 -t upload
```

Press RESET or replug the board to start the new firmware.

The firmware logs the mode, connection and advertising changes at 115200 baud on the board's UART TX pin (`TXD` on the ESP32-C6 board, GPIO 21 on the ESP32-C3), not over USB.

## Tests

The jiggler core has no hardware dependencies and is tested on the computer:

```bash
pio test -e native
```

The tests cover mode selection by clicks, holding the button to pair, the single-mode on/off toggle, movement timing and ranges, the ZIGZAG directions, waiting for a connection, restoring a saved mode, and the transitions the eyes use.

## Project structure

```
lib/
├── jiggler/          Core logic: modes, click selection, movement timing. Defines the Mouse and Indicator interfaces
├── jiggler_app/      Arduino runtime shared by every board: button, saved mode, serial log, watchdog
├── ble_hid_mouse/    Mouse over Bluetooth LE HID
├── led_indicator/    Indicator: blink patterns on one LED
├── eyes_display/     Indicator: eyes on a 172×320 ST7789 LCD
├── tween/            Timed, interruptible value transitions for the eyes
└── usb_port/         Switches the USB port's data lines off, leaving power
src/
├── esp32-c3-devkitm-1/main.cpp    Pins and parts of the ESP32-C3 board
└── esp32-c6-lcd-1-47/main.cpp     Pins and parts of the ESP32-C6 LCD board
test/
└── test_mouse_jiggler.cpp         Tests of the jiggler core
```

A board's `main.cpp` only lists its pins, its modes, its `Mouse` and its `Indicator`, and hands them to `JigglerApp`.

### Adding a device

1. Create a folder in `src/` named after the new environment, with a `main.cpp` that lists the board's pins, its modes, a `Mouse` and an `Indicator`.
2. Add the environment to `platformio.ini` with `extends = esp32`, the board, and a `build_src_filter` that selects that folder, as the two existing environments do.
3. For a new transport (USB HID on an ESP32-S2 or S3) or a new indicator, add a library in `lib/` that implements `Mouse` or `Indicator`.

A device with one mode toggles on every press. A device with several modes selects them by click count, in the order of its mode list.

## Configuration

| What | Where |
|------|-------|
| Movement interval and range of each mode, multi-click window, how long a hold is | `lib/jiggler/jiggler.cpp` |
| How long pairing lasts | `lib/ble_hid_mouse/ble_hid_mouse.cpp` |
| Button debounce time | `lib/jiggler_app/jiggler_app.cpp` |
| LED blink patterns | `lib/led_indicator/led_indicator.cpp` |
| Eye size, colours, pupil reach and animation timing | `lib/eyes_display/eyes_display.cpp` |
| Pins, modes and Bluetooth name of a board | `src/<environment>/main.cpp` |

## Troubleshooting

| Symptom | Check |
|---------|-------|
| Computer still goes to sleep | The jiggler is OFF (LED dark, eyes closed), or no computer is connected (LED double-blinks, eyes are closed and dim grey) |
| Computer wakes right after it is put to sleep | The jiggler is on and reconnects. Switch it off first |
| Pointer does not move on this computer | Another paired computer has the connection. Hold BOOT for 2 seconds to hand it over to this one |
| Computer does not reconnect after a firmware update | Remove the jiggler from the computer's Bluetooth devices and pair again |
| Screen stays on the old image after flashing | The board is in download mode. Press RESET |

## Technical details

- Framework: Arduino core 3.3.13 through the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform, pinned in `platformio.ini`
- Bluetooth: the core's BLE library (NimBLE) with its HID device profile
- Libraries: Bounce2 for the button, Adafruit ST7789 for the LCD

## License

This project is open source. Feel free to modify and use it for your own purposes.

## Disclaimer

This device is intended for legitimate use such as preventing sleep during presentations, monitoring tasks or media playback. Respect your organization's policies.
