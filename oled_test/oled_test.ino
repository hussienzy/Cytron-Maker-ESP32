/*********************************************************************
  This is an example for our Monochrome OLEDs based on SH110X drivers

  This example is for a 128x64 size display using I2C to communicate
  3 pins are required to interface (2 I2C and one reset)

  Adafruit invests time and resources providing this open source code,
  please support Adafruit and open-source hardware by purchasing
  products from Adafruit!

  Written by Limor Fried/Ladyada  for Adafruit Industries.
  BSD license, check license.txt for more information
  All text above, and the splash screen must be included in any redistribution

  i2c SH1106 modified by Rupert Hirst  12/09/21
*********************************************************************/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr int16_t SCREEN_WIDTH = 128;
constexpr int16_t SCREEN_HEIGHT = 64;
constexpr int8_t OLED_RESET = -1;  // No separate reset pin.

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(9600);
  delay(250);  // Allow the OLED to power up.

  if (!display.begin(OLED_ADDRESS, true)) {
    Serial.println(F("OLED initialization failed"));
    while (true) {
      delay(1000);
    }
  }

  // Show the library's Adafruit splash screen.
  display.display();
  delay(2000);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(8, 12);
  display.println(F("OLED test"));
  display.setCursor(8, 28);
  display.println(F("SH1106 128x64"));
  display.setCursor(8, 44);
  display.println(F("I2C address: 0x3C"));
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SH110X_WHITE);
  display.display();  // Send the drawing buffer to the OLED.
}

void loop() {
  // The image remains visible without redrawing it.
}
