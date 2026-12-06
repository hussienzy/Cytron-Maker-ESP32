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
#include <MAX30105.h>  // SparkFun's driver also supports MAX30102.

constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t SENSOR_ADDRESS = 0x57;
Adafruit_SH1106G display(128, 64, &Wire, -1);
MAX30105 sensor;

uint32_t red = 0;
uint32_t infrared = 0;
uint32_t lastSampleMs = 0;
uint32_t lastDisplayMs = 0;
bool haveSample = false;

void setup() {
  Serial.begin(115200);
  delay(250);

  if (!display.begin(OLED_ADDRESS, true)) {
    Serial.println(F("OLED initialization failed"));
    while (true) delay(1000);
  }
  display.display();  // Adafruit splash screen.
  delay(2000);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);

  if (!sensor.begin(Wire, I2C_SPEED_STANDARD, SENSOR_ADDRESS)) {
    Serial.println(F("MAX30102 not found at 0x57"));
    display.println(F("MAX30102 not found"));
    display.println(F("Address: 0x57"));
    display.println(F("Check power/SDA/SCL"));
    display.display();
    while (true) delay(1000);
  }

  // LED power, averaging, Red+IR mode, sample rate, pulse width, ADC range.
  // Mode 2 is required: MAX30102 has red and IR LEDs, no green LED.
  sensor.setup(0x1F, 4, 2, 100, 411, 4096);
  sensor.clearFIFO();
  Serial.println(F("MAX30102 ready: raw red and IR readings"));
}

void loop() {
  // Read both channels from the same FIFO sample and keep the latest pair.
  sensor.check();
  while (sensor.available()) {
    red = sensor.getFIFORed();
    infrared = sensor.getFIFOIR();
    sensor.nextSample();
    haveSample = true;
    lastSampleMs = millis();
  }

  const uint32_t now = millis();
  if (now - lastDisplayMs < 250) return;
  lastDisplayMs = now;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("MAX30102 RAW  0x57"));
  display.println();

  if (!haveSample || now - lastSampleMs > 2000) {
    display.println(F("Waiting for samples"));
    display.println(F("Check sensor wiring"));
    Serial.println(F("Waiting for sensor samples"));
  } else {
    display.print(F("Red: "));
    display.println(red);
    display.print(F("IR:  "));
    display.println(infrared);
    display.println();
    display.println(F("Place finger gently"));
    Serial.print(F("Red:"));
    Serial.print(red);
    Serial.print(F("\tIR:"));
    Serial.println(infrared);
  }
  display.display();
}
