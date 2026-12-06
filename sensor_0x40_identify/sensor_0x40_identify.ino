#include <Wire.h>

constexpr uint8_t ADDRESS = 0x40;

uint8_t crc8(const uint8_t *data, uint8_t length) {
  uint8_t crc = 0;
  for (uint8_t i = 0; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

void printHex(uint8_t value) {
  if (value < 16) Serial.print('0');
  Serial.print(value, HEX);
}

bool query(const uint8_t *command, uint8_t commandLength,
           uint8_t *data, uint8_t length, uint16_t waitMs = 1) {
  Wire.beginTransmission(ADDRESS);
  Wire.write(command, commandLength);
  const uint8_t status = Wire.endTransmission();
  if (status != 0) {
    Serial.print(F("  Command failed, I2C status: "));
    Serial.println(status);
    return false;
  }
  delay(waitMs);
  const uint8_t received = Wire.requestFrom(ADDRESS, length);
  if (received != length) {
    Serial.print(F("  Incomplete reply, bytes: "));
    Serial.println(received);
    while (Wire.available()) Wire.read();
    return false;
  }
  for (uint8_t i = 0; i < length; ++i) data[i] = Wire.read();
  Serial.print(F("  Reply:"));
  for (uint8_t i = 0; i < length; ++i) {
    Serial.print(' ');
    printHex(data[i]);
  }
  Serial.println();
  return true;
}

void identify() {
  Serial.println(F("\n=== Temperature/humidity sensor at 0x40 ==="));
  Wire.beginTransmission(ADDRESS);
  if (Wire.endTransmission() != 0) {
    Serial.println(F("No response at 0x40. Check 3.3V, GND, SDA and SCL."));
    return;
  }
  Serial.println(F("Device acknowledges 0x40."));

  // 0xFE is TI's manufacturer-ID pointer, but a soft reset on Si/SHT/HTU
  // devices. Wait 50 ms so those devices can recover before later probes.
  const uint8_t manufacturerCommand = 0xFE, deviceCommand = 0xFF;
  uint8_t manufacturer[2] = {}, device[2] = {};
  Serial.println(F("TI manufacturer register 0xFE (may reset Si/SHT/HTU):"));
  const bool manufacturerOK = query(&manufacturerCommand, 1, manufacturer, 2, 50);
  Serial.println(F("TI device register 0xFF:"));
  const bool deviceOK = query(&deviceCommand, 1, device, 2);
  if (manufacturerOK && deviceOK && manufacturer[0] == 0x54 && manufacturer[1] == 0x49) {
    if (device[0] == 0x10 && device[1] == 0x50) {
      Serial.println(F("TI HDC1080-compatible ID: manufacturer 0x5449, device 0x1050."));
    } else {
      Serial.println(F("TI manufacturer ID matches; device model needs checking."));
    }
    return;
  }

  const uint8_t commandA[] = {0xFA, 0x0F};
  const uint8_t commandB[] = {0xFC, 0xC9};
  uint8_t a[8] = {}, b[6] = {};
  Serial.println(F("Serial-number block A (FA 0F):"));
  const bool aOK = query(commandA, 2, a, 8);
  Serial.println(F("Serial-number block B (FC C9):"));
  const bool bOK = query(commandB, 2, b, 6);
  bool validCRC = aOK && bOK;
  if (validCRC) {
    for (uint8_t i = 0; i < 8; i += 2)
      validCRC = validCRC && crc8(&a[i], 1) == a[i + 1];
    validCRC = validCRC && crc8(b, 2) == b[2] && crc8(b + 3, 2) == b[5];
  }
  if (!validCRC) {
    Serial.println(F("No validated serial ID. Sensor model remains UNKNOWN."));
    Serial.println(F("This does not rule out an SHT20/SHT21/HTU21D or a clone."));
    return;
  }
  Serial.println(F("Serial CRC checks passed."));
  Serial.print(F("Model byte (SNB3): 0x"));
  printHex(b[0]);
  Serial.println();
  switch (b[0]) {
    case 0x0D: Serial.println(F("Si7013-compatible identification.")); break;
    case 0x14: Serial.println(F("Si7020-compatible identification.")); break;
    case 0x15: Serial.println(F("Si7021-compatible identification.")); break;
    default:
      Serial.println(F("Serial-command-compatible device; exact model UNKNOWN."));
      Serial.println(F("Do not infer SHT21/HTU21D solely from this response."));
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(); // Same default SDA/SCL pins as the working examples.
  Wire.setClock(100000);
  delay(2000);
  identify();
  Serial.println(F("Send r to repeat the diagnostic."));
}

void loop() {
  if (Serial.available()) {
    const char input = Serial.read();
    if (input == 'r' || input == 'R') identify();
  }
}
