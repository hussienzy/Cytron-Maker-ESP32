# APDS-9960 RGB colour test

APDS-9960 address: 0x39. SH1106 128x64 OLED: 0x3C. Uses the same default Wire SDA/SCL pins as the working OLED example. Connect the sensor to that shared bus and common GND. Use the supply voltage specified by your breakout and ensure I2C pull-ups are to 3.3 V for the ESP32. INT is not needed because this test polls the sensor.

Install **Adafruit APDS9960 Library** (with dependencies) in Arduino IDE, alongside **Adafruit SH110X** and **Adafruit GFX Library**. Open the matching .ino in this folder, select your existing board and port, and upload. Serial Monitor: **115200 baud**.

These are separate tests, not a combined heart-rate application. If the MAX30102 was previously running and remains powered, disconnect its power with the system off or fully power-cycle before testing; its active LEDs can interfere with optical sensing.

## Test RGB first

The display shows raw red, green, blue and clear-channel counts, updated four times per second. Clear measures broadband light; it is not a fourth colour. These are raw sensor counts, not calibrated 0–255 RGB values or colour names.

Under steady white light, hold red, green and blue objects near the sensor one at a time. Compare relative channel changes at the same distance and illumination. This module does not illuminate objects with white light. Covering the sensor should reduce counts. If readings saturate, reduce illumination, integration time (50 ms here), or gain (4x here). A sensor initialization error is shown on the OLED; missing data-ready status for two seconds displays a waiting/error message.

After checking RGB, upload ../apds9960_gesture/apds9960_gesture.ino.

## Validation

Calls and gesture constants were checked against the Adafruit APDS9960 library API. Not yet compiled for the exact board or hardware-tested. Existing OLED and MAX30102 tests remain separate. Adafruit notice and splash retained; see ../license.txt.
