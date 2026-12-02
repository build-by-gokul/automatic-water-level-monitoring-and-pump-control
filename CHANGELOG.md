# Changelog

All notable changes to the **Automatic Water Level Monitoring and Pump Control System** are documented here.

## [3.0.0] - 2026-12-01

### Added
- 6-state LED configuration (`0–30%` Red solid, `31–79%` Yellow solid, `80–90%` Green solid, `91–100%` Green 1000 ms blink, `>100%` Green 200 ms fast blink, Sensor Error Red 500 ms blink).
- Non-blocking `millis()` LED servicing (`serviceLeds()` and `waitAndBlink()`) to preserve accurate blink intervals during sensor sampling.
- 4-consecutive-batch EMI glitch filter (`MAX_ALLOWED_ERRORS = 4`) before fail-safe pump shutdown.
- Active-LOW relay pump loop (`ON <= 90%`, `OFF >= 99%`, hard stop `<= 23.0 cm`) with `3000 ms` bench cooldown and `WAIT` Serial status.

### Changed
- Relocated HC-SR04 `ECHO` from `D10` to `D11` and Relay `IN` from `D7` to `D6`.
- Updated linear calibration coefficients to `DISTANCE_SCALE = 1.0481`, `DISTANCE_OFFSET = 1.0200` (endpoint-verified within `±0.4 cm`).
- Reduced trimmed-mean batch from 11 to 7 samples (`45 ms` spacing) for faster loop response (~0.45 s).

### Removed
- Buzzer pin assignment and alert code omitted from current baseline after `D6` reassignment.

## [2.0.0] - 2026-11-30

### Added
- Sorted trimmed-mean outlier filter replacing simple mean averaging.
- Boot-glitch-safe active-LOW relay initialization and pump hysteresis/cooldown protection.
- Separated HC-SR04 sanity bounds (`4–300 cm`) from tank geometry (`24–106 cm`).

## [1.0.0] - 2026-11-29

### Added
- Standalone raw HC-SR04 diagnostic and independent 3-second relay test procedures.
- Verified physical tank dimensions (`24 cm` full, `106 cm` empty, `82 cm` usable height).
- Provisional 3-LED water-level monitoring sketch (`firmware/legacy/v1_provisional_monitor.ino`).
