# MAX30102 + SH1106 raw sensor test

For the Cytron Maker ESP32 project. OLED: SH1106 128x64 at `0x3C`. Sensor: GY-MAX30102 at `0x57`.

## Wiring

Keep the working OLED wiring. Connect the sensor SDA and SCL to the same SDA and SCL used by the OLED, and connect a common GND. Use the power input voltage specified for your particular GY-MAX30102 breakout; ensure SDA/SCL pull-ups are to ESP32-compatible 3.3 V. INT is not needed. This sketch uses the board's default Wire pins, as in the working OLED test.

## Libraries and upload

Install these in Arduino IDE Library Manager, including dependencies:

- Adafruit SH110X
- Adafruit GFX Library
- SparkFun MAX3010x Pulse and Proximity Sensor Library

The SparkFun library uses `MAX30105.h` and the `MAX30105` class for MAX30102 too. The sketch explicitly selects red + infrared mode (2); the MAX30102 has no green LED.

Open `max30102_oled_test.ino`, use the same board and port as the working OLED test, and upload. Set Serial Monitor to **115200 baud**.

## Expected result

After the two-second Adafruit splash, the OLED shows raw red and infrared ADC counts, refreshed four times per second. Serial Monitor shows the same values. Gently cover the sensor with a fingertip and keep it still; compare covered and uncovered readings. These are raw optical readings, not BPM or SpO2.

The sketch reads paired channels from the sensor FIFO continuously and only throttles screen updates. A missing sensor at startup produces a wiring error on the OLED; no fresh samples for two seconds produces a waiting message. Reset after fixing wiring. Persistent values near 262143 indicate saturation at this 18-bit setting; reduce LED brightness or adjust the ADC range if necessary.

## Validation

The standalone OLED test was confirmed working on hardware by the user. This combined sketch's calls were checked against the SparkFun driver API. It has not yet been compiled for the exact board or tested on hardware.

Adafruit attribution and splash are retained; see `../license.txt`.
