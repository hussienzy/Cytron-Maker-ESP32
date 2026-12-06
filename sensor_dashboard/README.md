# Gesture-controlled sensor dashboard

Five pages on the SH1106 128×64 OLED. All sensors keep running while you change pages.

| Page | Display |
| --- | --- |
| 1 | Temperature in °C with a thermometer graphic |
| 2 | Relative humidity in %RH with a cloud and rain graphic |
| 3 | Averaged BPM, a heart that flashes on accepted beats, and a scrolling measured optical pulse waveform |
| 4 | Temperature, humidity, BPM, and raw red/green/blue/clear light counts |
| 5 | NTP clock and date, defaulting to Malaysia time (UTC+8) |

**Swipe right for the next page; left for the previous page.** Pages wrap between 1 and 5. Directions are relative to the APDS-9960's mounting orientation. If needed, edit `REVERSE_GESTURES` or `SWAP_GESTURE_AXES` in `DashboardConfig.h`. Lift your hand away between swipes. Serial Monitor accepts `n` and `p` as a fallback.

The MAX30102 measures optical pulse (PPG), not electrical ECG. Page 3 plots the measured, DC-removed infrared signal with automatic scaling; it does not synthesize a medical ECG waveform. Motion/noise may still appear in the trace. BPM is an experimental estimate, not a medical measurement.

## Hardware

Use the same board selection and default SDA/SCL pins as the individually working examples. Connect all modules to the shared bus and common ground. Keep ESP32 I2C signals at 3.3 V and use each module's supported supply voltage; the pictured HDC1080 module specifies 3.3 V. No interrupt pins are required.

| Module | I2C address |
| --- | --- |
| SH1106 OLED | 0x3C |
| HDC1080 temperature/humidity | 0x40 |
| MAX30102 pulse | 0x57 |
| APDS-9960 colour/gesture | 0x39 |

Keep the optical sensors physically separated and avoid shining the APDS gesture LED into the MAX30102. Keep a fingertip steady on the MAX30102 and use the other hand to swipe over the APDS. Bright sunlight and changing hand pressure can disrupt either reading. Keep the HDC1080 away from ESP32 heat.

## Install and upload

1. Download this entire folder, including all `.h` files, keeping its name `sensor_dashboard`.
2. In Arduino IDE, install **Adafruit SH110X**, **Adafruit GFX Library**, **Adafruit APDS9960 Library**, and **SparkFun MAX3010x Pulse and Proximity Sensor Library**, accepting their dependencies (including Adafruit BusIO). `WiFi`, `Wire`, and time support come with the ESP32 board package.
3. Copy `wifi_secrets.example.h` to **`wifi_secrets.h`** in the same folder. Replace the example SSID and password in your local copy. That file is gitignored; do not upload credentials to GitHub. Without it the sketch compiles and sensor pages work, but the clock page asks for Wi-Fi details.
4. Edit `CLOCK_TIMEZONE` in `DashboardConfig.h` if you are outside Malaysia. `MYT-8` is POSIX timezone syntax for UTC+8.
5. Open `sensor_dashboard.ino`, choose your existing ESP32 board/port, and upload. Serial Monitor: **115200 baud**.

The classic ESP32 uses 2.4 GHz Wi-Fi. After connecting, allow a short time for NTP synchronization; the network must allow NTP traffic. If Wi-Fi is unavailable, the sensor pages remain usable. After the clock has synchronized once it continues locally through a Wi-Fi outage; after a power cycle it needs NTP again. This is not a battery-backed RTC. The “NTP set” label means time was initialized, not that a fresh NTP reply arrived on every frame.

## Acquisition and fault handling

- HDC1080: 14-bit sequential temperature/humidity readings about once per second, heater off; conversions are started and completed in separate loop iterations.
- MAX30102: red+IR mode, 400 samples/sec with four-sample averaging, yielding 100 pairs/sec. The hardware FIFO is drained directly in bounded I2C reads instead of using the library's four-slot software buffer. The library still provides configuration and `checkForBeat`.
- BPM: ignores the first two seconds of contact, averages up to four accepted intervals, and shows BPM after two intervals. Finger removal, missing samples, FIFO overflow, or absent beats clear the estimate. The demo accepts 40–220 BPM to reject some spurious peaks; this is not a definition of a normal heart rate. `FINGER_THRESHOLD` defaults to 50000 and may need adjustment from your covered/uncovered IR readings.
- Gesture: bounded reads from the gesture FIFO and an incremental horizontal swipe decoder avoid the library's blocking `readGesture()` loop. A 600 ms latch/cooldown prevents repeated page turns. It expires even if background FIFO samples keep arriving; a fresh directional crossing is required afterward. This decoder differs from the standalone example and needs verification on the physical module.
- RGB: reads approximately twice per second and may pause while gesture acquisition takes priority. Clear is broadband light, not another colour.
- Screen: 10 frames/sec over 400 kHz I2C. The waveform stores approximately five seconds of optical data at 25 plotted points/sec. No long delay or wait-for-Wi-Fi loop is used after setup.
- Startup failures appear in Serial Monitor and as unavailable values on affected pages. Other modules continue. Reset after fixing a missing module. Runtime read errors clear affected values, and the next service pass retries. Send `d` to see the count of pulse FIFO resets; repeated increments mean sampling is being interrupted and BPM should not be trusted.

## Validation

See `VALIDATION.md` for compile and host-test results. The individual sensor examples were reported working by the user. The combined dashboard still needs the physical acceptance checks below.

1. Confirm all three sensor startup statuses say OK, then test right/left navigation and page wrapping, including holding a hand over the gesture sensor without repeated page turns.
2. Compare temperature/humidity with the working standalone example. Check that RGB responds to coloured objects under steady illumination.
3. Keep a fingertip still for 10–15 seconds; compare BPM to the standalone test and a manually counted pulse. Check that removal clears BPM and that the trace responds to the real signal. Navigate while measuring, then send `d` to check for FIFO resets.
4. Verify clock/date and Malaysia timezone after Wi-Fi connects. Test missing/wrong Wi-Fi details: sensor pages should still work. After a successful sync, disconnect Wi-Fi and check that the clock keeps ticking.
5. If testing a disconnected module, power off before changing wiring. The remaining sensors/pages should still be available after reboot; use serial `n`/`p` if APDS is absent.

Adafruit notice and startup splash are retained; see the repository's `license.txt`.

## Gesture navigation fix

If the first dashboard stopped advancing after its first swipe, replace `DashboardLogic.h` with this version and upload again. Keep your existing `wifi_secrets.h` and `DashboardConfig.h`. The original decoder required a gap in FIFO samples to release its latch; continuous background traffic could lock it indefinitely. A regression test reproduces that failure and verifies navigation from page 2 to page 3 with uninterrupted background samples. Physical verification is still required.
