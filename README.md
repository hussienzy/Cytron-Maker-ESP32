# Cytron Maker ESP32

Sensor experiments using a shared I2C bus and a 128×64 SH1106 OLED.

## Combined dashboard

Start with [sensor_dashboard](sensor_dashboard/README.md) for the six-page application:

1. Temperature and thermometer graphic
2. Humidity and cloud graphic
3. Heart rate, animated heart, and measured optical pulse waveform
4. Sensor summary, including the last estimated colour name
5. NTP clock and date
6. Estimated colour name with saved white-reference calibration

Swipe right/left to navigate. Configure Wi-Fi locally using the provided example header; credentials are excluded from Git. See the dashboard README for libraries, upload instructions, timezone settings, and physical verification steps.

## Standalone examples

| Folder | Purpose | Hardware feedback |
| --- | --- | --- |
| [oled_test](oled_test) | SH1106 OLED at 0x3C | User confirmed working |
| [max30102_oled_test](max30102_oled_test) | Raw red/IR sensor data at 0x57 | User confirmed readings |
| [max30102_heart_rate](max30102_heart_rate) | Estimated BPM | User reported approximately 60 BPM; accuracy not established |
| [apds9960_rgb](apds9960_rgb) | RGB/clear light at 0x39 | User confirmed working |
| [apds9960_gesture](apds9960_gesture) | Directional gestures at 0x39 | User confirmed working |
| [sensor_0x40_identify](sensor_0x40_identify) | Identify the temperature/humidity module | Returned TI 0x5449 / device 0x1050 |
| [hdc1080_oled_test](hdc1080_oled_test) | Temperature/humidity at 0x40 | User confirmed working |

The combined application needs testing on the physical board even though the standalone examples work. Its gesture handling and sampling schedule differ to allow simultaneous operation. The MAX30102 provides optical PPG, not ECG or a medical-grade measurement.

Adafruit attribution and license are retained in the sketches and [license.txt](license.txt).
