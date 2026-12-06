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
#include <MAX30105.h>
#include <heartRate.h>

// Keep the shared bus at 400 kHz to minimize OLED refresh pauses.
Adafruit_SH1106G display(128, 64, &Wire, -1, 400000, 400000);
MAX30105 sensor;
constexpr uint32_t FINGER_THRESHOLD = 50000; // Tune using your raw IR readings.
constexpr uint32_t SAMPLE_RATE = 100; // 400 samples/sec / 4-sample averaging.
constexpr uint8_t RATE_COUNT = 4;
float rates[RATE_COUNT] = {};
uint8_t rateCount = 0, rateIndex = 0;
float averageBpm = 0;
uint32_t sampleNumber = 0, lastBeatSample = 0, contactSamples = 0;
uint32_t infrared = 0, lastSampleMs = 0, lastDisplayMs = 0;
bool haveBeat = false, fingerPresent = false, haveSample = false;

void resetRate() {
  haveBeat = false;
  rateCount = rateIndex = 0;
  averageBpm = 0;
}

void processSample(uint32_t ir) {
  ++sampleNumber;
  // Feed every sample so the library's filters can settle continuously.
  const bool beat = checkForBeat(ir);
  fingerPresent = ir >= FINGER_THRESHOLD;
  if (!fingerPresent) {
    contactSamples = 0;
    resetRate();
    return;
  }
  // Ignore the initial finger-placement transient for two seconds.
  if (contactSamples < 2 * SAMPLE_RATE) {
    ++contactSamples;
    return;
  }
  if (haveBeat && sampleNumber - lastBeatSample > 3 * SAMPLE_RATE) {
    resetRate(); // Do not keep displaying an old heart rate.
  }
  if (!beat) return;
  if (!haveBeat) {
    lastBeatSample = sampleNumber;
    haveBeat = true;
    return;
  }
  const uint32_t interval = sampleNumber - lastBeatSample;
  const float bpm = 60.0f * SAMPLE_RATE / interval;
  if (bpm > 220) return; // Ignore peaks too close to the previous beat.
  lastBeatSample = sampleNumber;
  if (bpm < 40) {
    resetRate();
    return;
  }
  rates[rateIndex] = bpm;
  rateIndex = (rateIndex + 1) % RATE_COUNT;
  if (rateCount < RATE_COUNT) ++rateCount;
  averageBpm = 0;
  for (uint8_t i = 0; i < rateCount; ++i) averageBpm += rates[i];
  averageBpm /= rateCount;
}

void setup() {
  Serial.begin(115200);
  delay(250);
  if (!display.begin(0x3C, true)) {
    Serial.println(F("OLED initialization failed"));
    while (true) delay(1000);
  }
  display.display(); // Retain Adafruit splash.
  delay(2000);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  if (!sensor.begin(Wire, I2C_SPEED_FAST, 0x57)) {
    display.println(F("MAX30102 not found"));
    display.println(F("Check wiring: 0x57"));
    display.display();
    Serial.println(F("MAX30102 not found at 0x57"));
    while (true) delay(1000);
  }
  // Brightness, averaging, Red+IR, sample rate, pulse width, ADC range.
  sensor.setup(0x1F, 4, 2, 400, 411, 4096);
  sensor.clearFIFO();
}

void loop() {
  // Process every buffered sample; do not add delay() to this loop.
  sensor.check();
  while (sensor.available()) {
    infrared = sensor.getFIFOIR();
    sensor.nextSample();
    processSample(infrared);
    haveSample = true;
    lastSampleMs = millis();
  }
  const uint32_t now = millis();
  const bool stale = !haveSample || now - lastSampleMs > 1000;
  if (stale) {
    resetRate();
    contactSamples = 0;
  }
  if (now - lastDisplayMs < 250) return;
  lastDisplayMs = now;
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("MAX30102 HEART RATE"));
  display.setCursor(0, 18);
  if (stale) display.println(F("No sensor samples"));
  else if (!fingerPresent) display.println(F("Place finger gently"));
  else if (rateCount < 2) display.println(F("Measuring... Hold still"));
  else {
    display.setTextSize(2);
    display.print(averageBpm, 0);
    display.println(F(" BPM"));
  }
  display.setTextSize(1);
  display.setCursor(0, 48);
  display.print(F("IR: "));
  display.println(infrared);
  display.display();
  Serial.print(F("IR:"));
  Serial.print(infrared);
  Serial.print(F("\tBPM:"));
  Serial.println(rateCount >= 2 && !stale ? averageBpm : 0, 1);
}
