#pragma once
#include <stdint.h>

// Single-byte control reads use repeated START, as in SparkFun's driver.
// FIFO reads use STOP after the pointer write, matching its proven check().
template <class Bus>
bool readPulseBytes(Bus &bus, uint8_t reg, uint8_t *data, uint8_t count) {
  bus.beginTransmission(uint8_t(0x57));
  bus.write(reg);
  if (bus.endTransmission(reg == 0x07) != 0) return false;
  if (bus.requestFrom(uint8_t(0x57), count) != count) {
    while (bus.available()) bus.read();
    return false;
  }
  for (uint8_t i = 0; i < count; ++i) data[i] = bus.read();
  return true;
}

inline uint32_t decodePulseIR(const uint8_t *pair) {
  return ((uint32_t(pair[3]) << 16) | (uint32_t(pair[4]) << 8) | pair[5]) & 0x3FFFF;
}

struct PulseRecovery {
  uint32_t lastAttempt = 0, lastSample = 0;
  bool attempted = false;
  bool due(uint32_t now, bool initialized) const {
    return !attempted || (uint32_t(now - lastAttempt) >= 3000 &&
           (!initialized || uint32_t(now - lastSample) >= 1500));
  }
  void starting(uint32_t now) { attempted = true; lastAttempt = lastSample = now; }
};
