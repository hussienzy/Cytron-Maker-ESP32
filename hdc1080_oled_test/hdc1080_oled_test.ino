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

constexpr uint8_t HDC_ADDRESS = 0x40;
Adafruit_SH1106G display(128, 64, &Wire, -1);

bool readRegister(uint8_t reg, uint16_t &value) {
  Wire.beginTransmission(HDC_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(HDC_ADDRESS, uint8_t(2)) != 2) {
    while (Wire.available()) Wire.read();
    return false;
  }
  const uint8_t high = Wire.read();
  const uint8_t low = Wire.read();
  value = (uint16_t(high) << 8) | low;
  return true;
}

void showError(const __FlashStringHelper *message) {
  Serial.println(message);
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("HDC1080 at 0x40"));
  display.println();
  display.println(message);
  display.println(F("Check power/SDA/SCL"));
  display.display();
}

bool readEnvironment(float &temperature, float &humidity) {
  // Writing pointer 0x00 triggers temperature then humidity in combined mode.
  Wire.beginTransmission(HDC_ADDRESS);
  Wire.write(uint8_t(0x00));
  if (Wire.endTransmission() != 0) return false;
  delay(20); // Allow both 14-bit conversions to finish.
  if (Wire.requestFrom(HDC_ADDRESS, uint8_t(4)) != 4) {
    while (Wire.available()) Wire.read();
    return false;
  }
  const uint8_t tHigh = Wire.read();
  const uint8_t tLow = Wire.read();
  const uint8_t hHigh = Wire.read();
  const uint8_t hLow = Wire.read();
  const uint16_t rawT = (uint16_t(tHigh) << 8) | tLow;
  const uint16_t rawH = (uint16_t(hHigh) << 8) | hLow;
  temperature = rawT * (165.0f / 65536.0f) - 40.0f;
  humidity = rawH * (100.0f / 65536.0f);
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(250);
  if (!display.begin(0x3C, true)) {
    Serial.println(F("OLED initialization failed"));
    while (true) delay(1000);
  }
  display.display(); // Retain Adafruit splash screen.
  delay(2000);
  display.setTextColor(SH110X_WHITE);

  uint16_t manufacturer = 0, device = 0;
  if (!readRegister(0xFE, manufacturer) || !readRegister(0xFF, device) ||
      manufacturer != 0x5449 || device != 0x1050) {
    showError(F("Sensor ID mismatch"));
    while (true) delay(1000);
  }

  // Register 0x02: combined T+RH mode, 14-bit resolution, heater off.
  Wire.beginTransmission(HDC_ADDRESS);
  Wire.write(uint8_t(0x02));
  Wire.write(uint8_t(0x10));
  Wire.write(uint8_t(0x00));
  const uint8_t status = Wire.endTransmission();
  uint16_t config = 0;
  // Ignore the read-only battery-status bit while checking configuration.
  if (status != 0 || !readRegister(0x02, config) || (config & 0x3700) != 0x1000) {
    showError(F("Sensor setup failed"));
    while (true) delay(1000);
  }
}

void loop() {
  float temperature, humidity;
  if (!readEnvironment(temperature, humidity)) {
    showError(F("Sensor read failed"));
    delay(1000);
    return; // Retry next time without displaying stale measurements.
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("HDC1080 TEMP/HUMIDITY"));
  display.setTextSize(2);
  display.setCursor(0, 20);
  display.print(temperature, 1);
  display.println(F(" C"));
  display.setCursor(0, 44);
  display.print(humidity, 1);
  display.println(F(" %RH"));
  display.display();

  Serial.print(F("Temperature: "));
  Serial.print(temperature, 1);
  Serial.print(F(" C\tHumidity: "));
  Serial.print(humidity, 1);
  Serial.println(F(" %RH"));
  delay(1000);
}
