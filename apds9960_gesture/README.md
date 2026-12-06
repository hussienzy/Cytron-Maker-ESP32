# APDS-9960 gesture test

APDS-9960 address: 0x39. SH1106 128x64 OLED: 0x3C. Uses the same default Wire SDA/SCL pins as the working OLED example. Connect the sensor to that shared bus and common GND. Use the supply voltage specified by your breakout and ensure I2C pull-ups are to 3.3 V for the ESP32. INT is not needed because this test polls the sensor.

Install **Adafruit APDS9960 Library** (with dependencies) in Arduino IDE, alongside **Adafruit SH110X** and **Adafruit GFX Library**. Open the matching .ino in this folder, select your existing board and port, and upload. Serial Monitor: **115200 baud**.

These are separate tests, not a combined heart-rate application. If the MAX30102 was previously running and remains powered, disconnect its power with the system off or fully power-cycle before testing; its active LEDs can interfere with optical sensing.

## Then test gestures

Bring a hand near the sensor to trigger proximity, then sweep across it a few centimetres above the sensor. Try left/right and up/down movements, lifting your hand away between swipes. Adjust distance and speed if needed; avoid direct sunlight.

The OLED shows the last detected direction and a count that increments for each event; Serial Monitor prints each direction. Labels are relative to the sensor's orientation and can appear rotated when the breakout is mounted differently. No gesture leaves the previous result visible. Adafruit's readGesture routine can wait while collecting a gesture, so this example should not be merged directly into a time-critical heart-rate loop.

## Validation

Calls and gesture constants were checked against the Adafruit APDS9960 library API. Not yet compiled for the exact board or hardware-tested. Existing OLED and MAX30102 tests remain separate. Adafruit notice and splash retained; see ../license.txt.
