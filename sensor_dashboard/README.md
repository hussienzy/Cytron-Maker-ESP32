# Gesture-controlled sensor dashboard

Six pages on the SH1106 128×64 OLED. Heart-rate sampling and temperature/humidity acquisition continue while you change pages; colour measurements are captured on page 6.

| Page | Display |
| --- | --- |
| 1 | Temperature in °C with a thermometer graphic |
| 2 | Relative humidity in %RH with a cloud and rain graphic |
| 3 | Averaged BPM, a heart that flashes on accepted beats, and a scrolling measured optical pulse waveform |
| 4 | Temperature, humidity, BPM, and the last estimated colour name |
| 5 | NTP clock and date, defaulting to Malaysia time (UTC+8) |
| 6 | One estimated colour name, using a saved white reference |

**Swipe right for the next page; left for the previous page.** Pages wrap between 1 and 6. Directions are relative to the APDS-9960's mounting orientation. If needed, edit `REVERSE_GESTURES` or `SWAP_GESTURE_AXES` in `DashboardConfig.h`. Lift your hand away between swipes. Serial Monitor accepts `n` and `p` as a fallback.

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
- Colour: page 6 opens a 60 ms colour-only acquisition window every 700 ms. Gesture/proximity sensing pauses for that window, then resumes. A new swipe is required after a window; if a very fast swipe is missed, try a slightly slower sweep. Other pages retain the working gesture schedule. The summary explicitly shows the last colour captured on page 6, not a live colour measurement. Clear is broadband light, not another colour.
- Screen: 10 frames/sec over 400 kHz I2C. The waveform stores approximately five seconds of optical data at 25 plotted points/sec. No long delay or wait-for-Wi-Fi loop is used after setup.
- Startup failures appear in Serial Monitor and as unavailable values on affected pages. MAX30102 initialization is retried every three seconds if it fails or samples stop; mode, sample rate and averaging are read back before accepting setup. HDC1080/APDS startup failures still require a reset after fixing wiring. Runtime pulse read errors clear the estimate. Send `d` for pulse status, initialization state, sample count, IR, I2C errors, FIFO reset count, retry count and pointer snapshots.

## Validation

See `VALIDATION.md` for compile and host-test results. The individual sensor examples were reported working by the user. The combined dashboard still needs the physical acceptance checks below.

1. Confirm all three sensor startup statuses say OK, then test right/left navigation and page wrapping, including holding a hand over the gesture sensor without repeated page turns.
2. Compare temperature/humidity with the working standalone example. Calibrate a white reference on page 6, then check colour names with coloured objects under steady illumination.
3. Keep a fingertip still for 10–15 seconds; compare BPM to the standalone test and a manually counted pulse. Check that removal clears BPM and that the trace responds to the real signal. Navigate while measuring, then send `d` to check for FIFO resets.
4. Verify clock/date and Malaysia timezone after Wi-Fi connects. Test missing/wrong Wi-Fi details: sensor pages should still work. After a successful sync, disconnect Wi-Fi and check that the clock keeps ticking.
5. If testing a disconnected module, power off before changing wiring. The remaining sensors/pages should still be available after reboot; use serial `n`/`p` if APDS is absent.

Adafruit notice and startup splash are retained; see the repository's `license.txt`.

## Gesture navigation fix

If the first dashboard stopped advancing after its first swipe, replace `DashboardLogic.h` with this version and upload again. Keep your existing `wifi_secrets.h` and `DashboardConfig.h`. The original decoder required a gap in FIFO samples to release its latch; continuous background traffic could lock it indefinitely. A regression test reproduces that failure and verifies navigation from page 2 to page 3 with uninterrupted background samples. Physical verification is still required.

## Colour page: set the white reference once

1. Navigate to page **6/6**. Keep the sensor and object at a fixed distance under steady white light; the APDS module does not provide white illumination.
2. Hold plain white paper over the sensor and let readings settle for 2–3 seconds.
3. In Serial Monitor at **115200 baud**, send **w**. Expect “White reference saved.” If rejected, improve illumination or reduce brightness/distance until the channels are neither too dark nor saturated.
4. Replace the paper with the object, keeping the lighting and distance the same. After three agreeing samples (roughly two seconds), one name appears. The white reference is retained in ESP32 flash across reboots; recalibrate if lighting or geometry changes.

Names include Red, Orange, Yellow, Green, Cyan, Blue, Purple, Magenta, Pink, Brown, White, Grey and Black. Low light, saturation and ambiguous/transitional readings show Too dark, Too bright or Uncertain instead. These are coarse, calibrated estimates, **not exact colour identification**. A low-reflectance object can be confused with insufficient illumination; black/grey/white and pink/brown especially depend on maintaining the white-reference conditions. The OLED cannot display an actual colour swatch because it is monochrome. The summary shows the last captured name rather than RGB numbers.

## If the heart page still has no samples

The earlier “No sensor data” message covered both failed startup and missing FIFO samples, so it did not establish the cause. This revision reads individual MAX30102 pointers and uses the FIFO STOP transaction from SparkFun's working driver, validates the sensor configuration, and retries initialization automatically. It retains the larger hardware-buffer draining needed for the dashboard.

- **MAX not found:** no valid MAX30102 part ID at 0x57; inspect power/SDA/SCL and startup messages.
- **MAX setup failed:** configuration did not read back correctly.
- **MAX I2C error / MAX FIFO error:** an I2C transfer failed or returned too few bytes.
- **Waiting samples / No new samples:** initialization succeeded but measurements have not arrived; automatic recovery runs.
- **Place finger / Hold still:** measurements are arriving; diagnosis then concerns contact, threshold or beat detection rather than missing data.

Send **d** twice, a few seconds apart, and share both lines if pulse still fails. This distinguishes a non-incrementing sample count from signal-quality problems. The heart page now includes the raw IR count. A fixed 50000 contact threshold can be tuned in DashboardConfig.h only after samples are confirmed present. Power off before changing wiring; avoid optical interference between the two optical modules.

## Updating from the five-page version

Replace the sketch and supporting headers, including new **ColorLogic.h** and **PulseIO.h**. Keep your existing **wifi_secrets.h** and any customised **DashboardConfig.h**. The earlier gesture latch fix remains in place. This update does not require new third-party libraries; Preferences comes with the ESP32 core.
