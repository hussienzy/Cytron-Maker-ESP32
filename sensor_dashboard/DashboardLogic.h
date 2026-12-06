#pragma once
#include <stdint.h>
#include <math.h>
#include <stdlib.h>

constexpr uint8_t PAGE_COUNT = 6;

inline uint8_t nextPage(uint8_t page, int direction) {
  return uint8_t((int(page) + direction + PAGE_COUNT) % PAGE_COUNT);
}

// Sample-clock timing avoids assigning the same timestamp to buffered beats.
struct PulseTracker {
  static constexpr uint32_t sampleRate = 100;
  uint32_t sample = 0, lastBeat = 0, contact = 0;
  float rates[4] = {}, bpm = 0;
  uint8_t count = 0, index = 0;
  bool anchored = false, finger = false;

  void clearRate() { anchored = false; count = index = 0; bpm = 0; }
  void reset() { clearRate(); contact = 0; finger = false; }
  bool add(uint32_t ir, bool beat, uint32_t threshold) {
    ++sample;
    finger = ir >= threshold;
    if (!finger) { reset(); return false; }
    if (contact < sampleRate * 2) { ++contact; return false; }
    if (anchored && sample - lastBeat > sampleRate * 3) clearRate();
    if (!beat) return false;
    if (!anchored) { lastBeat = sample; anchored = true; return false; }
    const float candidate = 60.0f * sampleRate / (sample - lastBeat);
    if (candidate > 220) return false;
    lastBeat = sample;
    if (candidate < 40) { clearRate(); return false; }
    rates[index] = candidate;
    index = (index + 1) % 4;
    if (count < 4) ++count;
    bpm = 0;
    for (uint8_t i = 0; i < count; ++i) bpm += rates[i];
    bpm /= count;
    return true;
  }
  bool ready() const { return finger && count >= 2; }
};

// One horizontal gesture per 600 ms, with a fresh crossing after rearming.
// Background FIFO traffic must never keep the navigation latch locked.
// Match the standalone Adafruit convention: L-R negative -> positive = RIGHT.
struct SwipeDecoder {
  int8_t previous = 0;
  bool latched = false;
  uint32_t lastData = 0, started = 0, latchedAt = 0;
  void quiet(uint32_t now) {
    if (latched) {
      if (uint32_t(now - latchedAt) >= 600) { previous = 0; latched = false; }
      return;
    }
    if (uint32_t(now - lastData) > 180) previous = 0;
  }
  void reset() { previous = 0; latched = false; }
  int add(uint8_t up, uint8_t down, uint8_t left, uint8_t right, uint32_t now) {
    quiet(now);
    if (latched) return 0;
    if (uint16_t(left) + right < 40) return 0;
    const int lr = 100 * (int(left) - right) / (int(left) + right);
    const int ud = uint16_t(up) + down ? 100 * (int(up) - down) / (int(up) + down) : 0;
    if (abs(lr) < 20 || abs(lr) < abs(ud)) return 0;
    lastData = now; // Only directional evidence extends the active gesture.
    const int8_t sign = lr > 0 ? 1 : -1;
    if (previous && uint32_t(now - started) > 1200) previous = 0;
    if (!previous) { previous = sign; started = now; return 0; }
    if (sign == previous) return 0;
    latched = true;
    latchedAt = now;
    return sign; // +1 right, -1 left.
  }
};
