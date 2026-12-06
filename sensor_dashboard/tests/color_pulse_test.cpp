#include "../ColorLogic.h"
#include "../PulseIO.h"
#include <cassert>
#include <cstdio>
#include <vector>

struct FakeWire {
  uint8_t address = 0, reg = 0, writeResult = 0;
  bool stop = false;
  unsigned requests = 0, index = 0;
  std::vector<uint8_t> reply;
  void beginTransmission(uint8_t addr) { address = addr; }
  void write(uint8_t value) { reg = value; }
  uint8_t endTransmission(bool sendStop) { stop = sendStop; return writeResult; }
  uint8_t requestFrom(uint8_t addr, uint8_t count) {
    assert(addr == 0x57); assert(count > 0); ++requests; index = 0;
    return uint8_t(reply.size());
  }
  bool available() { return index < reply.size(); }
  int read() { assert(available()); return reply[index++]; }
};

int main() {
  ColorReference reference;
  assert(reference.classify(200, 100, 50, 500) == NamedColor::Calibrate);
  reference = ColorReference(1000, 800, 600, 3000);
  assert(reference.valid());
  assert(reference.classify(1000, 800, 600, 3000) == NamedColor::White);
  assert(reference.classify(300, 240, 180, 900) == NamedColor::Grey);
  assert(reference.classify(10, 8, 6, 30) == NamedColor::Black);
  assert(reference.classify(0, 0, 0, 0) == NamedColor::TooDark);
  assert(reference.classify(1000, 800, 600, 18000) == NamedColor::TooBright);
  assert(reference.classify(900, 80, 60, 1800) == NamedColor::Red);
  assert(reference.classify(100, 720, 60, 1800) == NamedColor::Green);
  assert(reference.classify(100, 80, 540, 1800) == NamedColor::Blue);
  assert(reference.classify(900, 720, 60, 1800) == NamedColor::Yellow);
  assert(reference.classify(100, 720, 540, 1800) == NamedColor::Cyan);
  assert(reference.classify(900, 80, 540, 1800) == NamedColor::Magenta);
  ColorStabilizer stable;
  stable.add(NamedColor::Red); stable.add(NamedColor::Blue); stable.add(NamedColor::Red);
  assert(stable.shown == NamedColor::Uncertain);
  stable.add(NamedColor::Red); stable.add(NamedColor::Red);
  assert(stable.shown == NamedColor::Red);
  stable.add(NamedColor::TooDark);
  assert(stable.shown == NamedColor::TooDark);

  FakeWire bus;
  uint8_t data[6] = {};
  bus.reply = {0x15};
  assert(readPulseBytes(bus, 0xFF, data, 1));
  assert(!bus.stop && bus.address == 0x57 && bus.reg == 0xFF && data[0] == 0x15);
  bus.reply = {0x01, 0x23, 0x45, 0x02, 0x34, 0x56};
  assert(readPulseBytes(bus, 0x07, data, 6) && bus.stop);
  assert(decodePulseIR(data) == 0x23456);
  bus.reply = {0x00, 0x01}; // Incomplete sample must never become a pulse reading.
  assert(!readPulseBytes(bus, 0x07, data, 6));
  assert(!bus.available());
  bus.writeResult = 2;
  const unsigned requests = bus.requests;
  assert(!readPulseBytes(bus, 0x04, data, 1) && bus.requests == requests);

  PulseRecovery recovery;
  assert(recovery.due(0, false));
  recovery.starting(100);
  assert(!recovery.due(3099, false));
  assert(recovery.due(3100, false));
  recovery.starting(3100);
  recovery.lastSample = 6000;
  assert(!recovery.due(6500, true));
  assert(recovery.due(7500, true)); // No samples: recover even if init succeeded.
  recovery.starting(UINT32_MAX - 1000);
  assert(!recovery.due(500, false));
  assert(recovery.due(2000, false));
  puts("PASS: calibrated colour names/stability, pulse I2C failures/decoding, retry timing.");
}
