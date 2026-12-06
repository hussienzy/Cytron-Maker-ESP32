#include "../DashboardLogic.h"
#include <cassert>
#include <cstdio>

void feed(PulseTracker &pulse, int samples, int period) {
  for (int i = 0; i < samples; ++i) pulse.add(80000, i % period == 0, 50000);
}

int main() {
  assert(nextPage(4, 1) == 0);
  assert(nextPage(0, -1) == 4);
  PulseTracker pulse;
  feed(pulse, 1200, 100);
  assert(pulse.ready() && fabs(pulse.bpm - 60) < 0.01);
  pulse.add(1000, false, 50000);
  assert(!pulse.ready() && pulse.bpm == 0);
  feed(pulse, 800, 50);
  assert(pulse.ready() && fabs(pulse.bpm - 120) < 0.01);
  // A too-close noise peak must not move the beat anchor.
  const auto anchor = pulse.lastBeat;
  pulse.sample = anchor + 4;
  pulse.add(80000, true, 50000);
  assert(pulse.lastBeat == anchor);
  for (int i = 0; i < 301; ++i) pulse.add(80000, false, 50000);
  assert(!pulse.ready() && pulse.bpm == 0);
  pulse.reset();
  pulse.sample = UINT32_MAX - 250;
  feed(pulse, 1200, 100);
  assert(pulse.ready() && fabs(pulse.bpm - 60) < 0.01);

  SwipeDecoder swipe;
  assert(swipe.add(50, 50, 20, 100, 1000) == 0);
  assert(swipe.add(50, 50, 100, 20, 1100) == 1);
  assert(swipe.add(50, 50, 20, 100, 1150) == 0); // One event/pass.
  swipe.quiet(1400);
  assert(swipe.add(50, 50, 100, 20, 1800) == 0);
  assert(swipe.add(50, 50, 20, 100, 1900) == -1);
  swipe.reset();
  assert(swipe.add(100, 10, 55, 50, 2300) == 0); // Vertical/noisy hand.
  assert(swipe.add(10, 100, 50, 55, 2400) == 0);
  swipe.reset();
  assert(swipe.add(50, 50, 20, 100, UINT32_MAX - 30) == 0);
  assert(swipe.add(50, 50, 100, 20, 30) == 1); // millis wrap.
  // Regression: APDS can keep delivering neutral background FIFO samples.
  // After one swipe, later swipes must work without a gap in those samples.
  SwipeDecoder streaming;
  uint8_t page = 0;
  assert(streaming.add(50, 50, 20, 100, 1000) == 0);
  int event = streaming.add(50, 50, 100, 20, 1100);
  assert(event == 1);
  page = nextPage(page, event);
  assert(page == 1);
  for (uint32_t now = 1110; now < 2500; now += 10)
    assert(streaming.add(50, 50, 50, 50, now) == 0);
  assert(streaming.add(50, 50, 20, 100, 2500) == 0);
  event = streaming.add(50, 50, 100, 20, 2600);
  assert(event == 1);
  page = nextPage(page, event);
  assert(page == 2);
  // A stationary biased signal after cooldown cannot generate another event.
  for (uint32_t now = 2610; now < 5000; now += 10)
    assert(streaming.add(50, 50, 100, 20, now) == 0);
  puts("PASS: BPM timing, averaging, stale/contact reset, wraparound, page wrap, gesture direction/debounce.");
}
