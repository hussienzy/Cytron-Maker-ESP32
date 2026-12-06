# SH1106 OLED test

Minimal Arduino test for a 128×64 SH1106 I2C OLED at the 7-bit address `0x3C`.
It retains the driver, dimensions, default `Wire` bus, and reset setting from the user's working sketch.

## Run

1. In Arduino IDE Library Manager, install **Adafruit SH110X** and **Adafruit GFX Library**, including their dependencies (Adafruit BusIO).
2. Keep the wiring from the working example. This sketch uses the selected board's default SDA/SCL pins and no separate reset pin. Use a supply and I2C logic voltage supported by your board and OLED module.
3. Open `oled_test/oled_test.ino`, select your board and port, then upload.
4. Expect the Adafruit splash for two seconds, followed by a border and three lines: `OLED test`, `SH1106 128x64`, and `I2C address: 0x3C`.

The screen remains static; `loop()` does not need to redraw it. The initialization failure message appears in Serial Monitor at **9600 baud**. Successful initialization alone does not prove the panel works: verify the visible text and all four border edges.

## Simplification

Removed the explicit SPI include, unused bitmap data, shape demos, and endless falling-bitmap animation. Kept the Adafruit notice and library splash. Added a check of the initialization return value. This is a basic display test, not the complete original graphics demonstration.

## Validation

The original sketch was reported working on hardware by the user. This simplified version has not yet been compiled for a specific board or tested on hardware. Board selection is still needed for a meaningful compile check.
