# Validation

## Original dashboard compile checks: passed

Target: **ESP32 Dev Module**, FQBN `esp32:esp32:esp32`, Espressif Arduino core **2.0.17**. This is a compile target, not confirmation of the user's exact Arduino board selection.

| Build | Flash | Static RAM |
| --- | --- | --- |
| Without wifi_secrets.h (sensor-only fallback) | 426,017 bytes / 32% | 28,416 bytes / 8% |
| With example Wi-Fi credentials (Wi-Fi/NTP code enabled) | 784,505 bytes / 59% | 47,232 bytes / 14% |

The temporary Wi-Fi header contained only example placeholders and was removed after compilation. No credentials were used or uploaded. These figures do not include runtime heap allocations.

Library versions used:

- Adafruit SH110X 2.1.15
- Adafruit GFX Library 2.0.0
- Adafruit BusIO 1.17.4
- Adafruit APDS9960 Library 1.3.1
- SparkFun MAX3010x Pulse and Proximity Sensor Library 1.1.2

Reproduce with the libraries installed and:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 sensor_dashboard
```

## Host logic tests: passed

```sh
g++ -std=c++11 -Wall -Wextra -Werror sensor_dashboard/tests/logic_test.cpp -o /tmp/dashboard-logic-test
/tmp/dashboard-logic-test
```

Tests cover:

- 60/120 BPM sample timing and valid-only averaging
- Finger-removal and missing-beat reset
- Rejection of a too-close beat without moving the accepted beat anchor
- Sample-counter and millisecond-counter wraparound
- Page wrapping from 5 to 1 and 1 to 5
- Left/right gesture sequences, one event per pass, and vertical/noisy input rejection

## Not yet verified

No hardware was attached in this environment. Simultaneous sensor operation, gesture sensitivity/orientation, signal interference, optical waveform quality, live Wi-Fi/NTP connectivity, runtime heap usage, and physical OLED rendering still need the acceptance checks in README.md. Compilation does not establish medical accuracy or loss-free hardware sampling.

## Gesture lock-up fix

A new regression test first failed on the original decoder: one successful swipe followed by continuous neutral FIFO samples prevented the next swipe from advancing page 2 to page 3. The updated decoder passes that test and all previous logic tests. A stationary biased signal following the cooldown also produces no extra navigation events.

The revised dashboard compiles for the same ESP32/core/library target without a secrets header: 426,069 bytes flash (32%) and 28,424 bytes static RAM (8%). The Wi-Fi-enabled size table above describes the original dashboard build; the fix changes only the shared gesture decoder. The fix has not yet been verified on physical hardware.

## Six-page colour/pulse-recovery revision

Both current builds passed on ESP32 Dev Module with the same core/library versions listed above:

| Build | Flash | Static RAM |
| --- | --- | --- |
| No Wi-Fi secrets header | 432,089 bytes (32%) | 28,468 bytes (8%) |
| Example Wi-Fi header enabled | 790,249 bytes (60%) | 47,284 bytes (14%) |

The gesture regression/BPM tests pass with six-page wrapping. Additional `tests/color_pulse_test.cpp` host tests pass for white-reference colour classification, low-light/saturation handling, stable labels, single-register and FIFO I2C transaction framing, incomplete replies, NACKs, paired IR decoding, and recovery timing including counter wraparound. Run it with the same g++ flags used above.

The user confirmed gesture navigation now works, but reported “No sensor data” on the heart page. No hardware evidence yet establishes whether initialization or sample transfer failed. The revised acquisition/retry path and added diagnostics need a physical retest; successful compilation is not proof the user's pulse issue is resolved. The colour page's calibration, timing windows, saved Preferences, and optical classification also need physical validation.
