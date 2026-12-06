# Identify the temperature/humidity sensor at 0x40

Upload `sensor_0x40_identify.ino` using the same board and port as your working examples. No extra libraries are needed: this sketch uses Arduino Wire only. Keep the module on 3.3 V, common GND and the same default SDA/SCL pins.

Open Serial Monitor at **115200 baud**. Press the board's reset button, or send **r**, then copy the entire report into the chat. The OLED is not updated by this diagnostic; all results appear in Serial Monitor.

## What it checks

- Acknowledgement at 0x40.
- TI manufacturer/device ID registers: 0x5449 / 0x1050 indicates an HDC1080-compatible identification.
- Serial-number commands FA 0F and FC C9 used by Si70xx and some related sensors, including CRC-8 validation (polynomial 0x31, initial value zero).
- Si70xx model bytes 0x0D (Si7013), 0x14 (Si7020), and 0x15 (Si7021), only after serial CRC validation.

**The TI 0xFE probe is a soft-reset command on Si70xx/SHT2x/HTU21D devices.** The sketch waits 50 ms afterward. Run this as a standalone diagnostic; it may restore that sensor's default volatile configuration. It does not change other addressed devices or write persistent settings.

An acknowledgement, package shape, or serial response alone is not proof of a specific model. Unrecognized IDs are reported as UNKNOWN. Some modules/clones cannot be conclusively identified this way; report the raw bytes rather than selecting a driver based on an unsupported guess.

## Validation

Command layouts were checked against the Adafruit Si7021 driver and TI HDC1080 register conventions. This sketch has not yet been compiled for your exact board or run against the unidentified sensor. Hardware output is needed to identify it.
