#pragma once
#include <stdint.h>

// Retain the board's default SDA/SCL pins, as in the working tests.
constexpr uint32_t FINGER_THRESHOLD = 50000;
constexpr bool REVERSE_GESTURES = false;
constexpr bool SWAP_GESTURE_AXES = false; // true for a module rotated 90 degrees.
constexpr uint32_t SCREEN_INTERVAL_MS = 100; // 10 frames/sec, 400 kHz I2C.
constexpr char CLOCK_TIMEZONE[] = "MYT-8"; // POSIX convention: Malaysia UTC+8.
constexpr char NTP_SERVER[] = "pool.ntp.org";
