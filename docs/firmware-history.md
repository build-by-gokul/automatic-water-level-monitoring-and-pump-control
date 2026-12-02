# Firmware Version History & Documented Discrepancies

## Chronological Evolution

| Version | Date | Key Characteristics | Status |
| :--- | :--- | :--- | :--- |
| **v0.x (Early Prototypes)** | Pre-Nov 29, 2026 | `ECHO=D10`, `RELAY=D7`, `BUZZER=D6`; basic thresholds; medium band initially held prior state; simple averaging/median attempts; Nov 29 two-point calibration (`1.025 / +3.5`). | Superseded |
| **v1.0 (Provisional Monitor)** | Nov 2026 | `ECHO=D10`, 3 LEDs (`0–30 / 31–70 / 71–100%`), 10-sample simple mean, `1.05094 / 0.6004` calibration, `±5 cm` out-of-range lockout, no relay control. | Archived (`firmware/legacy/`) |
| **v2.0 (Filtered Relay Controller)** | Nov 30–Dec 1, 2026 | Added `RELAY_PIN=D6` (active-LOW, boot-safe), sorted trimmed mean (11 → 7 samples), cooldown timer, and `25%–90%` hysteresis before adapting to `90%–99%` loop. | Superseded |
| **v3.0 (Current Baseline)** | Dec 1, 2026 | `ECHO=D11`, `RELAY=D6`, `1.0481 / 1.0200` calibration, `90%–99%` refill cycle, `23.0 cm` overfill cutoff, 4-glitch fail-safe, 6-state non-blocking LEDs (`waitAndBlink`). | **Active Baseline** |

## Preserved Historical Discrepancies

1. **Scope Evolution:** Early discussions explored two tanks (~10 m apart), ESP8266 wireless links, LCD, and RS-485 without Wi-Fi. Current implementation is a local single-tank Arduino UNO controller.
2. **Pin Reassignments:** `ECHO` moved `D10 → D11`; `RELAY` moved `D7 → D6`; `BUZZER` removed from `D6`.
3. **Calibration Constants:** Nov 29 calculation gave `1.025 / +3.5`; v1.0 used `1.05094 / 0.6004`; v3.0 uses `1.0481 / 1.0200` (verified within `±0.4 cm` at endpoints); stabilized calculation yields `1.0568 / 0.4430` (optional).
4. **Motor Target Clarification:** Code comments reference future three-phase contactor integration, while bench load testing involved a 0.5 HP single-phase 230 V AC domestic pump. Both require external rated switching hardware and electrical isolation.
5. **Unused Hysteresis Constant:** `LED_HYSTERESIS = 2.0` remains declared in `v3.0`, whereas `determineWaterState()` applies explicit 1% border transitions (`30/31%`, `79/80%`, `90/91%`).
