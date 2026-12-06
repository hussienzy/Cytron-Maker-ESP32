# MAX30102 heart-rate estimate

Uses the same sensor at 0x57, SH1106 OLED at 0x3C, and default Wire pins as the working raw-reading example. Keep the same wiring. Both devices share a 400 kHz I2C bus.

Install Adafruit SH110X, Adafruit GFX Library, and SparkFun MAX3010x Pulse and Proximity Sensor Library (with dependencies). `heartRate.h` is included in the SparkFun library; no additional heart-rate library is required. Open `max30102_heart_rate.ino`, choose the same board/port as before, and upload. Serial Monitor: 115200 baud.

Place a fingertip gently and steadily over the sensor. Allow approximately 10–15 seconds to settle. The display shows Measuring until two accepted beat intervals are available, then the mean of up to four intervals expressed in BPM. Removing your finger clears the estimate. BPM of zero on Serial means no current accepted estimate.

## How it works

SparkFun's checkForBeat detects pulses in the infrared waveform. BPM = 60 / seconds between detected beats. The sensor uses 400 samples/second with 4-sample averaging, providing 100 FIFO samples/second. Sample counts determine beat intervals, so samples read together after an OLED update do not get the same timestamp. Every available sample is processed. OLED updates are limited to four per second and use 400 kHz I2C to keep pauses short. Do not add long delays or blocking work: dropped samples invalidate this timing assumption.

The first two seconds of finger contact are ignored to let the filters settle. Accepted estimates are limited to 40–220 BPM as a demo noise filter, not a definition of normal heart rate. No beat for three seconds clears the estimate. Missing samples for one second also clear it.

## Troubleshooting

`FINGER_THRESHOLD = 50000` is a starting heuristic, not universal finger detection. If Place finger persists, compare the IR values with and without a finger and set the threshold between those levels. Settings differ from the raw test's sampling rate, so use the IR value displayed here. Keep steady, light pressure and shield the sensor from strong ambient light. Saturated readings near 262143 or very weak signals require LED-current/ADC-range adjustment. Motion can produce false beats even within the accepted range.

This is an experimental heart-rate estimate, not a medical measurement. It does not calculate SpO2.

## Validation

Synthetic beat-event tests passed for 60 BPM, 120 BPM, finger-removal reset, and missing-beat timeout. These test the interval/averaging logic, not optical beat detection. The user confirmed the preceding raw-reading example works. The heart-rate integration was reviewed against SparkFun's example/API but has not yet been compiled for the exact board or tested on hardware. Verify on the physical board before relying on the result.

Adafruit attribution and splash retained; see ../license.txt.
