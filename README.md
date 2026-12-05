# Automatic Water Level Monitoring and Pump Control System

An Arduino UNO-based automatic water-level monitoring and pump-control system using a calibrated HC-SR04 ultrasonic sensor, trimmed-mean outlier filtering, active-LOW relay pump control with cooldown and fail-safe protection, and a 6-state non-blocking LED indicator interface.

> **Current Status:** Bench prototype **confirmed working** (sensing, calibration, 6-state LEDs, fault detection, and isolated relay switching). Field deployment with mains AC / three-phase pumps requires industrial contactor isolation, overload protection, increased cooldown timing, and qualified electrician installation.

---

## 1. Project Introduction

This repository documents the complete real-world engineering lifecycle of an automated water-tank monitoring and pump-control system—from initial multi-tank concepts and physical tank surveying through ultrasonic error root-cause analysis, multi-point linear calibration, EMI/power-supply troubleshooting, and non-blocking embedded firmware design.

## 2. Problem Statement

Manual operation of domestic and utility water pumps leads to frequent tank overflows, dry-running damage, and inconsistent water availability. Low-cost submerged probe sensors suffer from electrolysis and corrosion, while uncalibrated HC-SR04 ultrasonic sensors exhibit systematic `-4%` to `-6%` distance errors and noise spikes in humid tank environments.

## 3. Project Objectives

- Measure tank water level accurately without direct water contact.
- Identify and mathematically correct systematic HC-SR04 distance measurement errors.
- Reject multipath echo spikes and electrical switching glitches in firmware.
- Provide clear, flicker-free visual water-level status across normal, near-full, overfill, and sensor-fault states.
- Automate pump start/stop cycles via an isolated relay interface with overfill cutoff, anti-short-cycling cooldown, and sensor-failure shutoff.
- Establish a safe electrical control architecture for single-phase AC and future three-phase motor contactor integration.

## 4. Key Features

- **Calibrated Non-Contact Sensing:** Linear calibration (`scale = 1.0481`, `offset = +1.0200 cm`) validated within `±0.4 cm` at tank endpoints.
- **Trimmed-Mean Outlier Rejection:** 7-sample sorted batch dropping the highest and lowest extremes before averaging.
- **6-State Non-Blocking LED Interface:** Accurate `1000 ms`, `200 ms`, and `500 ms` blink rates serviced via `millis()` during sensor sampling.
- **Automatic Pump Control Loop:** Active-LOW relay control (`ON <= 90%`, `OFF >= 99%`), boot-glitch prevention, hard overfill cutoff (`<= 23.0 cm`), and restart cooldown timer.
- **EMI Glitch & Sensor-Failure Protection:** Ignores isolated single-batch noise spikes; forces pump OFF and blinks Red LED after 4 consecutive invalid measurement batches.
- **Live Serial Diagnostics:** Prints raw distance, calibrated distance, water percentage, pump state (`ON`/`OFF`/`WAIT`), and status label at `9600` baud.

## 5. Hardware Requirements

| Component | Quantity | Status in Current Prototype |
| :--- | :---: | :--- |
| Arduino UNO (ATmega328P) | 1 | Confirmed working |
| HC-SR04 Ultrasonic Sensor | 1 | Confirmed working |
| 5 V Active-LOW Relay Module | 1 | Confirmed working (bench) |
| Red, Yellow, Green 5 mm LEDs | 3 (1 each) | Confirmed working |
| Current-Limiting Resistors (220 Ω–330 Ω) | 3 | Recommended / standard LED protection |
| Isolated 5 V USB or 9 V 1 A DC Power Supply | 1 | Required for noise-free standalone operation |
| Buzzer | 1 | Purchased; **not configured** in latest firmware |
| 30 A Opto-Relay / AC Contactor + OLR + RC Snubber | 1 set | Required for real 230 V AC / 3-phase pump deployment |

## 6. Component Descriptions

- **Arduino UNO:** 5 V microcontroller running ultrasonic pulse timing (`pulseIn`), sorted trimmed-mean filtering, state machine logic, and relay actuation.
- **HC-SR04:** 40 kHz ultrasonic transceiver mounted above the tank's maximum water level; measures air-gap distance from the transducer face to the water surface.
- **Status LEDs:** Red (low / fault), Yellow (medium), and Green (high / near-full / overfill) provide immediate local diagnostics without a display.
- **5 V Pilot Relay Module:** Low-voltage switching interface driven by Arduino Pin `D6` (active-LOW). Intended as a **pilot stage** to drive a properly rated contactor coil—never to switch a three-phase motor directly.

## 7. Hardware Pin Configuration

### Current Verified Firmware Pin Map (`v3.0`)

| Component | Arduino UNO Pin | Direction | Notes |
| :--- | :---: | :---: | :--- |
| HC-SR04 `TRIG` | `D9` | `OUTPUT` | 10 µs ultrasonic trigger pulse |
| HC-SR04 `ECHO` | `D11` | `INPUT` | Relocated from earlier `D10` |
| Red LED | `D3` | `OUTPUT` | Low water (`0–30%`) / Sensor fault blink |
| Yellow LED | `D4` | `OUTPUT` | Medium water (`31–79%`) |
| Green LED | `D5` | `OUTPUT` | High (`80–90%`) / Near-full & Overfill blink |
| Relay Module `IN` | `D6` | `OUTPUT` | Active-LOW (`LOW = ON`, `HIGH = OFF`); relocated from `D7` |
| Buzzer | *Unassigned* | — | Previously attempted on `D6`; omitted in current firmware |

## 8. System Architecture

```mermaid
flowchart LR
    PSU["Isolated 5V/9V Power"] --> UNO["Arduino UNO"]
    HC["HC-SR04 Sensor (D9 TRIG, D11 ECHO)"] <--> UNO
    UNO --> LEDS["Status LEDs (D3 Red, D4 Yellow, D5 Green)"]
    UNO --> RELAY["5V Pilot Relay (D6 Active-LOW)"]
    RELAY -.->|"Pilot Control Signal Only"| PANEL["Contactor + Overload Relay + Float Interlock"]
    PANEL -.-> PUMP["AC / 3-Phase Water Pump"]
    UNO --> SER["Serial Monitor (9600 baud)"]
```

See [docs/architecture.md](docs/architecture.md) for full firmware flowcharts, pump state machine, and calibration pipeline diagrams.

## 9. Circuit Connections

- **HC-SR04:** `VCC` → `5V`, `GND` → `GND`, `TRIG` → `D9`, `ECHO` → `D11`.
- **LEDs:** Anodes to `D3` (Red), `D4` (Yellow), `D5` (Green) through 220 Ω–330 Ω resistors; cathodes to `GND`.
- **Relay Module (Logic Side):** `IN` → `D6`, `VCC` → `5V` (preferably dedicated isolated 5 V supply with opto-isolation jumper configured properly), `GND` → `GND`.
- **High-Voltage Load Side:** Do not wire AC mains or three-phase motor power directly through a standard 10 A hobby relay. See [docs/safety-and-motor-interface.md](docs/safety-and-motor-interface.md).

## 10. Tank Geometry and Calibration

Physical dimensions measured from the front transducer face of the mounted HC-SR04:

| Reference Point | Physical Distance | Water Level (%) |
| :--- | :---: | :---: |
| Overfill Cutoff (Hard Stop) | `<= 23.0 cm` | `> 100%` |
| Full / Overfill Mark | `24.0 cm` | `100%` |
| Midpoint Reference | `65.0 cm` | `50%` |
| Low / Empty Reference | `106.0 cm` | `0%` |
| Usable Water Height | `82.0 cm` | `0% – 100%` |

Raw HC-SR04 tests revealed a consistent `-4.2%` to `-5.8%` proportional under-reading caused primarily by ambient temperature/humidity increasing the speed of sound above the nominal 20 °C `343 m/s` assumption, combined with oscillator tolerance and acoustic reference plane offset. Active linear correction in firmware:

$$\text{Corrected Distance (cm)} = (\text{Raw Distance} \times 1.0481) + 1.0200$$

Full calibration tables, regression analysis, and historical coefficient discrepancies are documented in [docs/calibration-and-filtering.md](docs/calibration-and-filtering.md).

## 11. Sensor Measurement Methodology

1. Emit a `10 µs` trigger pulse on `D9` and measure echo width on `D11` with a `30,000 µs` timeout.
2. Convert duration using `cm = (duration * 0.0343f) / 2.0f`, rejecting readings outside `4.0–300.0 cm`.
3. Collect `NUM_SAMPLES = 7` readings spaced `45 ms` apart (`waitAndBlink(45)` allows reverberations to decay while keeping LEDs responsive).
4. Require at least `MIN_VALID_SAMPLES = 5` valid readings.
5. Sort valid samples ascending, discard `1` lowest and `1` highest outlier (`TRIM_COUNT = 1`), and average the remaining middle samples.

## 12. Water-Level Calculation

```cpp
float correctedDistance = (rawDistance * DISTANCE_SCALE) + DISTANCE_OFFSET;
float rawPercent = ((EMPTY_DISTANCE - correctedDistance) / USABLE_HEIGHT) * 100.0;
float displayPercent = constrain(rawPercent, 0.0, 100.0);
```

Overfill detection inspects `correctedDistance <= OVERFILL_THRESHOLD_CM` (`23.0 cm`) prior to clamping so readings above 100% remain detectable.

## 13. Pump-Control Algorithm

- **Start Condition:** Pump turns **ON** when `levelPercent <= 90.0%` (`~32.2 cm`) and `MIN_PUMP_OFF_MS` has elapsed since the previous stop.
- **Stop Condition:** Pump turns **OFF** when `levelPercent >= 99.0%` (`~24.8 cm`) or `correctedDistance <= 23.0 cm` (hard overfill stop).
- **Refill Loop:** After stopping at full, the pump remains OFF while water drains from `99%` to `90.1%`, then restarts at `<= 90%`.
- **Boot Safety:** `digitalWrite(RELAY_PIN, RELAY_OFF_STATE)` executes before `pinMode(RELAY_PIN, OUTPUT)` to eliminate power-on relay clicks.
- **Cooldown Note:** `MIN_PUMP_OFF_MS = 3000UL` (3 s) is configured for rapid bench testing. Increase to `120000UL`–`180000UL` (2–3 min) before controlling a physical AC motor.

## 14. LED Indication

| Water Level / Condition | Active LED | Pattern | Blink Interval |
| :--- | :--- | :--- | :---: |
| `0% – 30%` (or below 0% mark) | Red (`D3`) | Solid ON | — |
| `31% – 79%` | Yellow (`D4`) | Solid ON | — |
| `80% – 90%` | Green (`D5`) | Solid ON | — |
| `91% – 100%` | Green (`D5`) | Blinking | `1000 ms` |
| Above `100%` (`<= 23.0 cm`) | Green (`D5`) | Fast Blinking | `200 ms` |
| Sensor Failure (`>= 4` bad batches) | Red (`D3`) | Blinking | `500 ms` |

## 15. Buzzer Functionality and Status

**Status: Discussed & Attempted Earlier — Not Implemented in Current Firmware.** Early prototypes attempted audible empty/full/error alerts on `D6`, but the original buzzer module failed to operate. Although a replacement buzzer was purchased, `D6` was reassigned to `RELAY_PIN` in the current working firmware. Re-integrating the buzzer on a free digital pin (e.g., `D7` or `D8`) is tracked in the roadmap.

## 16. Error Detection

- Individual echoes timing out (`duration == 0`) or falling outside `4.0–300.0 cm` are discarded.
- If fewer than `5` of `7` pings succeed, the batch fails and increments `consecutiveErrors`.
- Transient EMI glitches (`1–3` failed batches) are logged without stopping the pump.
- Reaching `MAX_ALLOWED_ERRORS = 4` consecutive failed batches triggers fail-safe mode: `setPump(false)` immediately de-energizes the relay and sets `STATE_SENSOR_ERROR` (Red LED `500 ms` blink).

## 17. Software Architecture

- **Main Sketch:** [firmware/water_level_controller/water_level_controller.ino](firmware/water_level_controller/water_level_controller.ino)
- **Key Functions:** `readSingleDistance()`, `readFilteredRawDistance()`, `determineWaterState()`, `serviceLeds()`, `waitAndBlink()`, `updatePumpControl()`, `setPump()`.
- **Timing Design:** Non-blocking `millis()` timers manage both LED blink cadence and pump restart cooldown.

## 18. Installation and Setup

1. Clone this repository:
   ```bash
   git clone https://github.com/build-by-gokul/automatic-water-level-monitoring-and-pump-control.git
   ```
2. Open `firmware/water_level_controller/water_level_controller.ino` in Arduino IDE (no external libraries required).
3. Select **Board: Arduino Uno** and the corresponding COM/serial port.
4. Verify `RELAY_ACTIVE_LOW` matches your relay board (`true` for standard opto-isolated modules).
5. Upload and open **Serial Monitor** at `9600` baud.

## 19. Testing Instructions

1. **Relay Isolation Check:** Flash `test/relay_standalone_test/relay_standalone_test.ino` first (with AC disconnected) and verify 3-second audible clicks.
2. **Raw Sensor Check:** Flash `test/ultrasonic_raw_diagnostic/ultrasonic_raw_diagnostic.ino` and log raw readings at `24`, `50`, `65`, `80`, and `106 cm` with the sensor rigidly mounted.
3. **Full Firmware Bench Verification:** Flash `water_level_controller.ino` and test target positions across all 6 LED states (`106`, `65`, `36`, `28`, `22 cm`, plus obstructed/unplugged `ECHO`) while monitoring `Pump: ON / OFF / WAIT` in Serial Monitor.

## 20. Troubleshooting History

- **Systematic Distance Shortfall (`-4.5` to `-5.8 cm`):** Isolated via standalone diagnostic sketch; corrected via linear calibration (`1.0481`, `1.0200`).
- **24 cm Reading Jitter (`1.86 cm` spread):** Reduced to `0.03 cm` by rigid perpendicular mounting away from walls.
- **Relay Non-Response in Integrated Code:** Standalone test proved active-LOW relay hardware worked; control state machine logic was corrected.
- **Relay Chattering Under 0.5 HP AC Pump Load:** Traced directly to connecting/using the laptop AC adapter (mains EMI ground loop / regulator thermal cycling); completely stable on isolated USB power. Full log in [docs/troubleshooting-and-testing.md](docs/troubleshooting-and-testing.md).

## 21. Current Implementation Status

| Subsystem | Status |
| :--- | :--- |
| Tank geometry (`24` / `106` / `82 cm`) | Confirmed physically |
| HC-SR04 endpoint calibration (`24 cm`, `106 cm`) | Confirmed working (`±0.4 cm`) |
| Midpoint (`65 cm`) calibrated verification | Not yet verified |
| 6-state LED firmware & trimmed-mean filter | Confirmed in code / user-verified |
| Active-LOW relay bench switching | Confirmed working (isolated power) |
| Buzzer alerts | Not implemented in current firmware |
| Permanent AC / 3-phase contactor panel | Planned — not yet field-validated |

## 22. Known Limitations

- Unsealed HC-SR04 transducers degrade in continuous high-humidity tank environments.
- Fixed speed-of-sound constant (`0.0343 cm/µs`) drifts `~0.18% / °C` (`~1.9 cm` per `10 °C` shift at `106 cm`).
- `3000 ms` bench cooldown is too short for physical AC motor start/stop longevity.
- `LED_HYSTERESIS = 2.0` is declared as a constant, while active border switching uses 1% integer bands (`30/31%`, `79/80%`, `90/91%`).
- Software fault shutoff cannot replace a physical hardwired high-level float switch.

## 23. Future Improvements

- Upgrade sensing to a waterproof ultrasonic module (e.g., A02YYUW) and add DS18B20 temperature compensation.
- Deploy a 30 A opto-isolated relay or industrial AC contactor with thermal overload relay, RC snubber, and HOA selector switch.
- Re-integrate audible buzzer warnings on `D7` or `D8`.
- Validate the `65 cm` midpoint and optionally update calibration constants to the stabilized fine-tuned fit (`1.0568`, `0.4430`).
- Explore low-power wireless telemetry for multi-tank (ground + rooftop) monitoring.

## 24. Safety Considerations

- Never drive a 230 V AC or three-phase motor directly from Arduino GPIO or an underrated 10 A hobby relay.
- Use an AC-3 rated contactor, thermal overload relay (OLR) / MPCB, RC snubber, proper earthing, and an insulated enclosure.
- Include a hardwired Normally Closed (NC) mechanical float switch in series with the contactor coil for independent overfill protection.
- All mains and three-phase electrical work must be designed, wired, and inspected by a qualified electrician. See [docs/safety-and-motor-interface.md](docs/safety-and-motor-interface.md).

## 25. Project Photographs and Diagrams

Architecture and logic diagrams are available in [docs/architecture.md](docs/architecture.md). Hardware installation and prototype photographs are stored in [images/](images/README.md):

| Tank Sensor Mounting | Tank Cable Routing | Enclosure Internal Wiring |
| :---: | :---: | :---: |
| ![HC-SR04 Mounted Under Tank Lid](images/tank-lid-sensor-mounting.jpg) | ![Overhead Tank Cable Routing](images/tank-exterior-cable-routing.jpg) | ![Controller Internal Wiring](images/enclosure-internal-wiring.jpg) |

| Controller Powered On | Controller Front Panel |
| :---: | :---: |
| ![Controller Enclosure Powered On](images/controller-enclosure-powered-on.jpg) | ![Controller Enclosure Front View](images/controller-enclosure-front-view.jpg) |

## License

This project is released under the [MIT License](LICENSE).
