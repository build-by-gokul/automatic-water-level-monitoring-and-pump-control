# Troubleshooting & Testing Log

## 1. Systematic Ultrasonic Under-Reading

- **Symptom:** Sensor consistently read `4.5–5.8 cm` shorter than tape-measured distances.
- **Diagnostic Test:** Removed all water-level math and ran standalone raw distance logging at `106 cm` (13 readings averaged `101.52 cm`).
- **Resolution:** Confirmed physical/timing scale error; implemented linear calibration (`1.0481 * raw + 1.0200`).

## 2. High Reading Jitter at 24 cm (`21.00–22.86 cm`)

- **Symptom:** `1.86 cm` swing at close range (`24 cm`) vs. `0.66 cm` at `106 cm`.
- **Root Cause:** Hand-held angular tilt and strong close-range side reflections.
- **Resolution:** Rigid perpendicular mounting reduced spread to `0.03 cm` (`22.28–22.31 cm`).

## 3. False `OUT OF RANGE` Cutoffs (Legacy v1.0)

- **Symptom:** Previous calibration (`1.05094 / 0.6004`) mapped raw `105 cm` to `~111 cm`, triggering `distance > EMPTY_DISTANCE + 5` and turning all LEDs OFF.
- **Resolution:** Separated physical HC-SR04 fault boundaries (`4.0–300.0 cm`) from tank geometry (`24–106 cm`). Readings below `106 cm` safely show `0% LOW WATER`; readings `<= 23.0 cm` trigger `OVERFILL WARNING`.

## 4. Integrated Relay Non-Response (Nov 29)

- **Symptom:** Relay did not operate reliably in early integrated code.
- **Diagnostic Test:** Flashed standalone 3-second toggle test (`test/relay_standalone_test/`). Confirmed audible clicking, red indicator LED toggling, green power LED steady, and active-LOW logic (`LOW = ON`).
- **Resolution:** Fixed control state branches and moved to explicit active-LOW constants with boot-glitch protection.

## 5. Relay Chattering When 0.5 HP AC Pump Connected (Dec 1)

- **Symptom:** Relay remained rock-solid with no motor attached; once the 0.5 HP single-phase AC pump was connected, the relay rapidly cycled ON/OFF even while the Yellow LED remained steady.
- **Root-Cause Isolation:** User verified that running the Arduino on the laptop USB cable (battery-powered, floating from mains) eliminated the chattering completely, whereas connecting/using the laptop AC adapter immediately reproduced the ON/OFF cycling.
- **Root Cause:** AC mains EMI / ground-loop noise coupling through the laptop SMPS adapter (and/or regulator thermal cycling if powered from a high-voltage DC adapter) plus inductive switching transients from the 0.5 HP AC pump.
- **Mitigation Applied & Recommended:** Added 4-consecutive-batch glitch immunity (`MAX_ALLOWED_ERRORS = 4`) in firmware; documented mandatory hardware fixes (isolated 5 V/9 V standalone adapter on separate wall socket, 30 A opto-relay or AC contactor, RC snubber across switching contacts/coil).

## 6. Buzzer Failure

- **Symptom:** Early buzzer on `D6` did not sound.
- **Status:** Replacement unit purchased; `D6` was subsequently reassigned to `RELAY_PIN`. Buzzer support deferred to a future firmware release on a spare digital pin.

## 7. Validation Summary Matrix

| Test Case | Expected Result | Observed Result | Status |
| :--- | :--- | :--- | :--- |
| Standalone Relay Toggle (3 s) | Audible click + LED toggle | Click & LED confirmed | **Passed** |
| Raw Endpoint Stabilization (`24 cm`) | Spread `< 0.3 cm` | `22.28–22.31 cm` (`0.03 cm`) | **Passed** |
| Calibrated Full (`24 cm`) | `~24.0 cm`, `~100%`, Pump `OFF` | `24.38 cm`, `99.5%`, Pump `OFF` | **Passed** |
| Calibrated Empty (`106 cm`) | `~106.0 cm`, `~0%`, Pump `ON` | `105.71 cm`, `0.4%`, Pump `ON` | **Passed** |
| Calibrated Midpoint (`65 cm`) | `~65.0 cm`, `~50%`, Yellow LED | *Not yet logged* | **Not verified** |
| 6-State LED & Blink Timings | Exact solid / 1000 ms / 200 ms / 500 ms | User-reported working (`v3.0`) | **User-confirmed** |
| Long-Duration Wet Tank Endurance | Multi-day stability under humidity | *Not yet conducted* | **Not verified** |
