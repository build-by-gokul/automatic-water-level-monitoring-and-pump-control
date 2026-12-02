# Electrical Safety & Motor Interface Architecture

> **CRITICAL SAFETY WARNING:** Mains single-phase (230 V AC) and three-phase (400/415 V AC) electrical circuits are lethal. All AC power wiring, contactor panels, earthing, and protection devices **must be designed, installed, and tested by a qualified electrician** in compliance with local electrical codes.

## 1. Fundamental Isolation Rule

- **Never connect a 230 V AC or three-phase motor directly to an Arduino pin or a standard 10 A hobby relay module.**
- Inductive pump motors draw 4×–7× locked-rotor inrush current on startup and generate high-voltage switching arcs that weld hobby relay contacts and reset microcontrollers.
- The Arduino UNO + 5 V opto-isolated relay must function strictly as a **low-voltage pilot stage**.

## 2. Recommended Control Chain (Single-Phase & Three-Phase)

```text
[Arduino UNO D6]
       │
       ▼
[5V Opto-Isolated Pilot Relay] (Isolated 5V supply, JD-VCC separated)
       │ (COM / NO switches control coil voltage ONLY)
       ▼
[Manual / Off / Auto (HOA) Selector Switch] ──► (Manual bypasses Arduino)
       │ (Auto path)
       ▼
[Thermal Overload Relay NC Contact (95-96)] ──► Cuts coil on overcurrent / phase loss
       │
       ▼
[Hardwired Mechanical NC High-Level Float Switch] ──► Independent overfill backup
       │
       ▼
[AC-3 Rated Contactor Coil (A1-A2) + RC Snubber] ──► Switches R-Y-B or L-N Motor Power
```

## 3. Mandatory Field Deployment Checklist

- **Contactor & Overload Protection:** Size an AC-3 rated magnetic contactor above motor full-load current, paired with a Thermal Overload Relay (OLR) or Motor Protection Circuit Breaker (MPCB) for overcurrent, locked-rotor, and single-phasing protection.
- **EMI Suppression:** Install a rated RC Snubber (e.g., `100 Ω 1 W` + `0.1 µF 400–630 V X2` capacitor, or OEM contactor coil suppressor) across the contactor coil (`A1–A2`) to eliminate switching transients.
- **Power Supply Isolation:** Power the Arduino from a dedicated, isolated 5 V USB or 9 V 1 A DC adapter plugged into a separate circuit/socket from the pump. Keep low-voltage sensor wires (`TRIG`/`ECHO`) physically separated (`≥ 20–30 cm`) from AC mains cabling.
- **Hardware Overfill Backup:** Firmware sensor-error shutdown is not a substitute for a physical mechanical NC float switch mounted at the overfill line.
- **Motor Cooldown Configuration:** Before field operation, change `MIN_PUMP_OFF_MS` from `3000UL` (bench setting) to `120000UL–180000UL` (2–3 minutes) to prevent motor winding overheating from frequent restarts across the `90%–99%` fill band.
- **Enclosure & Earthing:** House control electronics in a sealed, moisture-resistant IP-rated enclosure away from tank condensation, with proper metallic frame earthing on the pump and panel.
