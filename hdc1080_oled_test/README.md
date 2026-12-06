# HDC1080 temperature and humidity on OLED

The user diagnostic returned TI manufacturer ID 0x5449 and device ID 0x1050 at 0x40, identifying an HDC1080-compatible device. This example checks those IDs at startup, then displays temperature in degrees Celsius and relative humidity in percent on the SH1106 128x64 OLED at 0x3C.

## Upload

Keep the same default SDA/SCL connections as the working OLED and diagnostic sketches. The sensor board is labelled 3.3 V: connect its supply to 3.3 V and share GND. No address conflict exists between the OLED and HDC1080.

Open `hdc1080_oled_test.ino` and use the same Arduino board and port. Keep **Adafruit SH110X**, **Adafruit GFX Library**, and their dependencies installed. No additional sensor library is needed: the sketch implements the small HDC1080 register interface directly using Wire.

Serial Monitor: **115200 baud**. Expect the Adafruit splash for two seconds, then temperature and humidity updated approximately once per second. The OLED is monochrome; C means Celsius and %RH means relative humidity.

## Sensor settings and errors

The sketch sets configuration 0x1000: sequential temperature/humidity acquisition, both at 14-bit resolution, heater off. It waits 20 ms after triggering a conversion and reads the four result bytes together. It checks the configuration readback, I2C acknowledgements, and reply lengths. Failed reads replace the display with an error and retry; initialization errors require a reset after fixing the issue.

Temperature = raw / 65536 * 165 - 40. Humidity = raw / 65536 * 100. Settings and equations follow the [TI HDC1080 datasheet](https://www.ti.com/lit/ds/symlink/hdc1080.pdf).

Keep the sensor away from the ESP32's heat and allow it to settle in room air. The displayed decimal place is formatting, not a claim of 0.1-degree accuracy. This standalone example does not run heart-rate or gesture detection.

## Validation

Register settings and conversions reviewed against TI's datasheet. Not yet compiled for the exact board or tested on hardware. The user's earlier identification test succeeded; verify these measurements on the board next.

Adafruit notice and splash retained; see ../license.txt.
