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
