# Contributing

Contributions, calibration validation logs, and hardware interface improvements are welcome.

1. **Preserve Hardware Accuracy:** Do not modify confirmed tank dimensions (`24.0 cm` / `106.0 cm`) or calibration constants without documenting physical tape-measured raw datasets.
2. **Test Safely:** Never submit untested mains AC wiring changes; keep low-voltage control logic cleanly separated from high-voltage actuation notes.
3. **Commit Style:** Use clear, descriptive commit messages (e.g., `firmware: add DS18B20 speed-of-sound compensation`, `docs: add 65cm midpoint validation log`).
4. **Pull Requests:** Describe the hardware setup tested, Serial Monitor verification output, and any pinout changes.
