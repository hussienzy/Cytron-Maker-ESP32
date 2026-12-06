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
#include <WiFi.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Adafruit_APDS9960.h>
#include <MAX30105.h>
#include <heartRate.h>
#include "DashboardConfig.h"
#include "DashboardLogic.h"

#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#else
constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";
#endif

Adafruit_SH1106G display(128, 64, &Wire, -1, 400000, 400000);
Adafruit_APDS9960 apds;
MAX30105 maxSensor;
PulseTracker pulse;
SwipeDecoder swipe;
constexpr uint8_t HDC = 0x40, MAX_ADDRESS = 0x57, APDS = 0x39;
bool hdcOK = false, maxOK = false, apdsOK = false;
bool environmentValid = false, colorValid = false, pulseValid = false;
bool measuringEnvironment = false, ntpStarted = false;
float temperature = 0, humidity = 0, opticalDC = 0;
uint16_t red = 0, green = 0, blue = 0, clearLight = 0;
uint32_t infrared = 0, lastPulseSample = 0, lastBeatAnimation = 0;
uint32_t lastEnvironment = 0, environmentStarted = 0, lastColor = 0;
uint32_t lastColorRead = 0, lastFrame = 0, lastGesturePoll = 0, lastSwipe = 0;
uint32_t fifoDrops = 0;
uint8_t page = 0, waveformHead = 0, waveformDivider = 0;
int32_t waveform[128] = {};
bool waveformPrimed = false;

bool readBytes(uint8_t address, uint8_t reg, uint8_t *data, uint8_t length) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(address, length) != length) {
    while (Wire.available()) Wire.read();
    return false;
  }
  for (uint8_t i = 0; i < length; ++i) data[i] = Wire.read();
  return true;
}

bool writeByte(uint8_t address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg); Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool initEnvironment() {
  uint8_t manufacturer[2], device[2];
  if (!readBytes(HDC, 0xFE, manufacturer, 2) || !readBytes(HDC, 0xFF, device, 2)) return false;
  if (manufacturer[0] != 0x54 || manufacturer[1] != 0x49 || device[0] != 0x10 || device[1] != 0x50) return false;
  Wire.beginTransmission(HDC);
  Wire.write(uint8_t(0x02)); Wire.write(uint8_t(0x10)); Wire.write(uint8_t(0));
  if (Wire.endTransmission() != 0) return false;
  uint8_t config[2];
  return readBytes(HDC, 0x02, config, 2) && (config[0] & 0x37) == 0x10;
}

void serviceEnvironment(uint32_t now) {
  if (!hdcOK) return;
  if (!measuringEnvironment && now - lastEnvironment >= 1000) {
    lastEnvironment = now;
    Wire.beginTransmission(HDC); Wire.write(uint8_t(0x00));
    if (Wire.endTransmission() != 0) { environmentValid = false; return; }
    measuringEnvironment = true;
    environmentStarted = now;
  }
  if (!measuringEnvironment || now - environmentStarted < 20) return;
  measuringEnvironment = false;
  if (Wire.requestFrom(HDC, uint8_t(4)) != 4) {
    while (Wire.available()) Wire.read();
    environmentValid = false; return;
  }
  uint8_t bytes[4];
  for (uint8_t i = 0; i < 4; ++i) bytes[i] = Wire.read();
  const uint16_t t = (uint16_t(bytes[0]) << 8) | bytes[1];
  const uint16_t h = (uint16_t(bytes[2]) << 8) | bytes[3];
  temperature = t * (165.0f / 65536.0f) - 40.0f;
  humidity = h * (100.0f / 65536.0f);
  environmentValid = true;
}

void resetPulse() {
  pulse.reset(); pulseValid = false; waveformPrimed = false;
  waveformDivider = waveformHead = 0;
  for (auto &value : waveform) value = 0;
}

void discardPulseFIFO() {
  // Re-anchor timing after loss; never calculate BPM across missing samples.
  maxSensor.clearFIFO();
  resetPulse(); ++fifoDrops;
}

void processPulse(uint32_t ir, uint32_t now) {
  infrared = ir;
  const bool beat = checkForBeat(ir);
  if (pulse.add(ir, beat, FINGER_THRESHOLD)) lastBeatAnimation = now;
  pulseValid = true; lastPulseSample = now;
  if (!pulse.finger) {
    if (waveformPrimed) {
      for (auto &value : waveform) value = 0;
      waveformPrimed = false;
    }
    return;
  }
  if (!waveformPrimed) { opticalDC = float(ir); waveformPrimed = true; }
  opticalDC += 0.02f * (float(ir) - opticalDC);
  // 25 trace points/sec, approximately five seconds across the OLED.
  if (++waveformDivider >= 4) {
    waveformDivider = 0;
    waveform[waveformHead] = int32_t(float(ir) - opticalDC);
    waveformHead = (waveformHead + 1) % 128;
  }
}

void servicePulse(uint32_t now) {
  if (!maxOK) return;
  // Bypass the library's four-slot software buffer: drain the 32-entry HW FIFO.
  uint8_t state[3]; // write pointer, overflow counter, read pointer (0x04..0x06).
  if (!readBytes(MAX_ADDRESS, 0x04, state, 3)) { resetPulse(); return; }
  if (state[1] & 0x1F) { discardPulseFIFO(); return; }
  uint8_t available = (state[0] - state[2]) & 0x1F;
  while (available) {
    const uint8_t count = available > 5 ? 5 : available;
    uint8_t bytes[30]; // Five paired Red+IR samples fit in a 32-byte I2C buffer.
    if (!readBytes(MAX_ADDRESS, 0x07, bytes, count * 6)) { discardPulseFIFO(); return; }
    for (uint8_t i = 0; i < count; ++i) {
      const uint8_t *p = bytes + i * 6 + 3;
      const uint32_t ir = ((uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2]) & 0x3FFFF;
      processPulse(ir, now);
    }
    available -= count;
  }
  if (pulseValid && now - lastPulseSample > 1000) resetPulse();
}

void changePage(int direction) {
  page = nextPage(page, direction);
  Serial.print(F("Page: ")); Serial.println(page + 1);
}

void serviceGestures(uint32_t now) {
  if (!apdsOK || now - lastGesturePoll < 10) return;
  lastGesturePoll = now;
  uint8_t level = 0, status = 0;
  if (!readBytes(APDS, 0xAF, &status, 1) || !readBytes(APDS, 0xAE, &level, 1)) return;
  if (status & 0x02) { // Gesture FIFO overflow: discard the incomplete swipe.
    uint8_t config = 0;
    if (readBytes(APDS, 0xAB, &config, 1)) writeByte(APDS, 0xAB, config | 0x04);
    swipe.reset(); return;
  }
  if (level == 0) { swipe.quiet(now); return; }
  if (level > 32) level = 32;
  while (level) {
    const uint8_t count = level > 8 ? 8 : level;
    uint8_t bytes[32];
    if (!readBytes(APDS, 0xFC, bytes, count * 4)) { swipe.reset(); return; }
    for (uint8_t i = 0; i < count; ++i) {
      const uint8_t *p = bytes + i * 4;
      int direction = SWAP_GESTURE_AXES ? swipe.add(p[2], p[3], p[0], p[1], now)
                                         : swipe.add(p[0], p[1], p[2], p[3], now);
      if (direction && now - lastSwipe >= 600) {
        if (REVERSE_GESTURES) direction = -direction;
        changePage(direction); lastSwipe = now;
      }
    }
    level -= count;
  }
}

void serviceColor(uint32_t now) {
  if (!apdsOK || now - lastColorRead < 500) return;
  lastColorRead = now;
  uint8_t status = 0, values[8];
  if (readBytes(APDS, 0x93, &status, 1) && (status & 0x01) && readBytes(APDS, 0x94, values, 8)) {
    clearLight = (uint16_t(values[1]) << 8) | values[0];
    red = (uint16_t(values[3]) << 8) | values[2];
    green = (uint16_t(values[5]) << 8) | values[4];
    blue = (uint16_t(values[7]) << 8) | values[6];
    colorValid = true; lastColor = now;
  }
  if (now - lastColor > 3000) colorValid = false;
}

void serviceClock() {
  static uint32_t lastReconnect = 0;
  if (WIFI_SSID[0] && WiFi.status() != WL_CONNECTED && millis() - lastReconnect > 30000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }
  if (!ntpStarted && WiFi.status() == WL_CONNECTED) {
    configTzTime(CLOCK_TIMEZONE, NTP_SERVER, "time.google.com");
    ntpStarted = true;
  }
}

void thermometerIcon() {
  display.drawRoundRect(10, 17, 10, 25, 5, SH110X_WHITE);
  display.fillCircle(15, 43, 8, SH110X_WHITE);
  display.fillCircle(15, 43, 5, SH110X_BLACK);
  if (environmentValid) {
    int height = int(temperature * 0.44f);
    if (height < 0) height = 0;
    if (height > 22) height = 22;
    display.fillRect(13, 40 - height, 5, height + 4, SH110X_WHITE);
    display.fillCircle(15, 43, 3, SH110X_WHITE);
  }
  for (int y = 20; y <= 36; y += 8) display.drawFastHLine(23, y, 4, SH110X_WHITE);
}

void cloudIcon() {
  display.fillCircle(12, 29, 7, SH110X_WHITE);
  display.fillCircle(21, 24, 9, SH110X_WHITE);
  display.fillCircle(31, 29, 7, SH110X_WHITE);
  display.fillRect(12, 28, 20, 9, SH110X_WHITE);
  for (int x = 13; x <= 33; x += 10) display.drawLine(x, 41, x - 3, 47, SH110X_WHITE);
}

void heartIcon(bool expanded) {
  const int r = expanded ? 4 : 3;
  display.fillCircle(7, 21, r, SH110X_WHITE);
  display.fillCircle(14, 21, r, SH110X_WHITE);
  display.fillTriangle(3, 22, 18, 22, 10, expanded ? 34 : 31, SH110X_WHITE);
}

void drawWaveform() {
  // This is measured optical PPG, not a synthesized ECG trace.
  int32_t span = 30;
  for (const auto value : waveform) if (abs(value) > span) span = abs(value);
  int previousY = 44;
  for (int x = 0; x < 128; ++x) {
    const int32_t value = waveform[(waveformHead + x) % 128];
    const int y = 44 - int(value * 9 / span);
    if (x) display.drawLine(x - 1, previousY, x, y, SH110X_WHITE);
    previousY = y;
  }
}

void render(uint32_t now) {
  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SH110X_WHITE); display.setTextWrap(false);
  display.setCursor(0, 0);
  switch (page) {
    case 0:
      display.print(F("TEMPERATURE")); thermometerIcon();
      display.setTextSize(2); display.setCursor(39, 25);
      if (environmentValid) display.print(temperature, 1); else display.print(F("--"));
      display.setTextSize(1); display.setCursor(98, 45); display.print(F("deg C"));
      break;
    case 1:
      display.print(F("HUMIDITY")); cloudIcon();
      display.setTextSize(2); display.setCursor(43, 25);
      if (environmentValid) display.print(humidity, 1); else display.print(F("--"));
      display.setTextSize(1); display.setCursor(103, 45); display.print(F("%RH"));
      break;
    case 2:
      display.print(F("HEART / OPTICAL PULSE"));
      heartIcon(pulse.ready() && now - lastBeatAnimation < 180);
      display.setCursor(26, 18);
      if (!maxOK || !pulseValid) display.print(F("No sensor data"));
      else if (!pulse.finger) display.print(F("Place finger"));
      else if (!pulse.ready()) display.print(F("Hold still..."));
      else { display.setTextSize(2); display.print(pulse.bpm, 0); display.setTextSize(1); display.print(F(" BPM")); }
      drawWaveform();
      break;
    case 3:
      display.print(F("SENSOR SUMMARY"));
      display.setCursor(0, 13);
      if (environmentValid) { display.print(temperature, 1); display.print(F(" C   ")); display.print(humidity, 1); display.print(F(" %")); }
      else display.print(F("T / RH unavailable"));
      display.setCursor(0, 24); display.print(F("Heart: "));
      if (pulseValid && pulse.ready()) { display.print(pulse.bpm, 0); display.print(F(" BPM")); } else display.print(F("-- BPM"));
      display.setCursor(0, 35);
      if (colorValid) {
        display.print(F("R:")); display.print(red); display.print(F(" G:")); display.print(green);
        display.setCursor(0, 46); display.print(F("B:")); display.print(blue); display.print(F(" C:")); display.print(clearLight);
      } else display.print(F("RGB unavailable"));
      break;
    case 4: {
      display.print(F("NTP CLOCK"));
      const time_t current = time(nullptr);
      struct tm local;
      if (current > 1700000000 && localtime_r(&current, &local)) {
        char text[24];
        strftime(text, sizeof(text), "%H:%M:%S", &local);
        display.setTextSize(2); display.setCursor(15, 15); display.print(text);
        display.setTextSize(1); display.setCursor(6, 36);
        strftime(text, sizeof(text), "%a %d %b %Y", &local); display.print(text);
        display.setCursor(0, 46);
        display.print(WiFi.status() == WL_CONNECTED ? F("NTP set / WiFi online") : F("Running / WiFi offline"));
      } else {
        display.setCursor(0, 19);
        if (!WIFI_SSID[0]) { display.println(F("Set WiFi details in")); display.setCursor(0, 31); display.print(F("wifi_secrets.h")); }
        else if (WiFi.status() != WL_CONNECTED) display.print(F("Connecting to WiFi..."));
        else display.print(F("Waiting for NTP..."));
      }
      break;
    }
  }
  display.setTextSize(1); display.setCursor(0, 57);
  display.print(page + 1); display.print(F("/5"));
  for (uint8_t i = 0; i < 5; ++i) {
    if (page == i) display.fillCircle(48 + i * 10, 60, 2, SH110X_WHITE);
    else display.drawCircle(48 + i * 10, 60, 2, SH110X_WHITE);
  }
  if (!apdsOK) { display.setCursor(102, 57); display.print(F("n/p")); }
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(); Wire.setClock(400000); Wire.setTimeOut(20);
  delay(250);
  if (!display.begin(0x3C, true)) {
    Serial.println(F("OLED initialization failed"));
    while (true) delay(1000);
  }
  display.display(); delay(2000); // Adafruit splash before sampling starts.
  hdcOK = initEnvironment();
  apdsOK = apds.begin(50, APDS9960_AGAIN_4X, APDS, &Wire);
  if (apdsOK) { apds.enableColor(true); apds.enableProximity(true); apds.enableGesture(true); }
  maxOK = maxSensor.begin(Wire, I2C_SPEED_FAST, MAX_ADDRESS);
  if (maxOK) {
    maxSensor.setup(0x1F, 4, 2, 400, 411, 4096); // 100 averaged pairs/sec.
    maxSensor.clearFIFO();
  }
  if (WIFI_SSID[0]) {
    WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD); // No wait-for-connection loop.
  }
  // WiFi startup can briefly pause setup, so begin sampling with a clean FIFO.
  if (maxOK) maxSensor.clearFIFO();
  Serial.printf("HDC1080: %s | APDS9960: %s | MAX30102: %s\n", hdcOK ? "OK" : "MISSING", apdsOK ? "OK" : "MISSING", maxOK ? "OK" : "MISSING");
  Serial.println(F("Swipe RIGHT: next; LEFT: previous. Serial n/p also changes page."));
}

void loop() {
  servicePulse(millis());
  serviceGestures(millis());
  servicePulse(millis());
  serviceEnvironment(millis());
  serviceColor(millis());
  serviceClock();
  if (Serial.available()) {
    const char command = Serial.read();
    if (command == 'n' || command == 'N') changePage(1);
    if (command == 'p' || command == 'P') changePage(-1);
    if (command == 'd') { Serial.print(F("Pulse FIFO resets: ")); Serial.println(fifoDrops); }
  }
  const uint32_t now = millis();
  if (now - lastFrame >= SCREEN_INTERVAL_MS) {
    servicePulse(now); lastFrame = now; render(now);
    servicePulse(millis());
  }
  delay(1); // Yield to ESP32 networking; sensor work continues on every page.
}
