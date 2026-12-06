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
#include <Adafruit_APDS9960.h>

Adafruit_SH1106G display(128, 64, &Wire, -1);
Adafruit_APDS9960 apds; // Fixed I2C address: 0x39.

void setup() {
  Serial.begin(115200);
  delay(250);
  if (!display.begin(0x3C, true)) {
    Serial.println(F("OLED initialization failed"));
    while (true) delay(1000);
  }
  display.display(); // Adafruit splash.
  delay(2000);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  if (!apds.begin(50, APDS9960_AGAIN_4X, 0x39, &Wire)) {
    display.println(F("APDS9960 not found"));
    display.println(F("Check wiring: 0x39"));
    display.display();
    Serial.println(F("APDS9960 initialization failed at 0x39"));
    while (true) delay(1000);
  }
  apds.enableColor(true);
  display.println(F("Waiting for RGB..."));
  display.display();
}

void loop() {
  static uint32_t lastUpdate = 0;
  static uint32_t lastReading = millis();
  const uint32_t now = millis();
  if (now - lastUpdate < 250) return;
  lastUpdate = now;

  if (!apds.colorDataReady()) {
    if (now - lastReading > 2000) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(F("No fresh RGB data"));
      display.println(F("Check sensor wiring"));
      display.display();
      Serial.println(F("No fresh RGB data"));
    }
    return;
  }
  uint16_t red, green, blue, clear;
  apds.getColorData(&red, &green, &blue, &clear);
  lastReading = now;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("APDS9960 RGB  0x39"));
  display.println();
  display.print(F("Red:   ")); display.println(red);
  display.print(F("Green: ")); display.println(green);
  display.print(F("Blue:  ")); display.println(blue);
  display.print(F("Clear: ")); display.println(clear);
  display.display();

  Serial.print(F("Red:")); Serial.print(red);
  Serial.print(F("\tGreen:")); Serial.print(green);
  Serial.print(F("\tBlue:")); Serial.print(blue);
  Serial.print(F("\tClear:")); Serial.println(clear);
}
