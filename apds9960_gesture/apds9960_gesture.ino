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
  apds.enableColor(false);
  apds.enableProximity(true); // Proximity triggers gesture acquisition.
  apds.enableGesture(true);
  display.println(F("APDS9960 GESTURES"));
  display.println();
  display.println(F("Swipe above sensor"));
  display.display();
}

void loop() {
  // Poll continuously; the library collects and decodes the gesture FIFO.
  const uint8_t gesture = apds.readGesture();
  const char *direction = nullptr;
  switch (gesture) {
    case APDS9960_UP:    direction = "UP"; break;
    case APDS9960_DOWN:  direction = "DOWN"; break;
    case APDS9960_LEFT:  direction = "LEFT"; break;
    case APDS9960_RIGHT: direction = "RIGHT"; break;
    default: return; // Keep the last detected direction visible.
  }

  static uint32_t gestureCount = 0;
  ++gestureCount;
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("APDS9960 GESTURES"));
  display.setTextSize(2);
  display.setCursor(0, 20);
  display.println(direction);
  display.setTextSize(1);
  display.setCursor(0, 48);
  display.print(F("Count: "));
  display.println(gestureCount);
  display.display();
  Serial.println(direction);
}
