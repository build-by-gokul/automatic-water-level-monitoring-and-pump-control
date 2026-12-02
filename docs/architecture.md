# System & Firmware Architecture

All diagrams below reflect the exact implemented `v3.0` firmware (`firmware/water_level_controller/water_level_controller.ino`).

## 1. System Block Diagram

```mermaid
flowchart TB
    subgraph Sensing["Sensing Layer"]
        WATER["Tank Water Surface (24 cm Full - 106 cm Empty)"]
        HCSR04["HC-SR04 Ultrasonic Sensor"]
        WATER <-->|"40 kHz Acoustic Echo"| HCSR04
    end

    subgraph Control["Control Layer (Isolated 5V/9V Supply)"]
        UNO["Arduino UNO (ATmega328P)"]
        HCSR04 -->|"ECHO (D11)"| UNO
        UNO -->|"TRIG (D9)"| HCSR04
        UNO -->|"D3"| RLED["Red LED (0-30% / Fault)"]
        UNO -->|"D4"| YLED["Yellow LED (31-79%)"]
        UNO -->|"D5"| GLED["Green LED (80-100% / Overfill)"]
        UNO -->|"USB 9600 baud"| SERIAL["Serial Monitor Diagnostics"]
    end

    subgraph Actuation["Actuation & Power Layer"]
        UNO -->|"D6 Active-LOW"| PILOT["5V Opto-Isolated Pilot Relay"]
        PILOT -.->|"Control Coil Only"| INTERLOCK["HOA Selector + OLR (95-96) + NC Float Switch"]
        INTERLOCK -.->|"Coil A1-A2 + RC Snubber"| CONTACTOR["Rated AC / 3-Phase Contactor"]
        CONTACTOR -.-> MOTOR["Water Pump Motor"]
    end
```

## 2. Firmware Execution Flowchart

```mermaid
flowchart TD
    START(["Power On / setup"]) --> INIT["Set RELAY_PIN OFF before OUTPUT\nConfigure TRIG/ECHO & LEDs\nInit Serial 9600"]
    INIT --> READ["readFilteredRawDistance()\n7 pings @ 45ms via waitAndBlink()"]
    READ --> VALID{"Valid samples >= 5?"}
    VALID -- No --> ERRINC["consecutiveErrors++"]
    ERRINC --> ERRCHK{"consecutiveErrors >= 4?"}
    ERRCHK -- Yes --> FAILSAFE["setPump(false)\nSTATE_SENSOR_ERROR (Red 500ms blink)\nPrint ERROR"]
    ERRCHK -- No --> WAIT1["waitAndBlink(100)"]
    FAILSAFE --> WAIT1
    WAIT1 --> READ

    VALID -- Yes --> ERRCLR["consecutiveErrors = 0"]
    ERRCLR --> CAL["corrected = raw * 1.0481 + 1.0200\nlevel = constrain((106 - corrected)/82 * 100, 0, 100)"]
    CAL --> STATE["determineWaterState(corrected, level)"]
    STATE --> LED["serviceLeds()"]
    LED --> PUMP["updatePumpControl(corrected, level)"]
    PUMP --> PRINT["Print Raw, Corrected, Level, Pump, Status"]
    PRINT --> WAIT2["waitAndBlink(100)"]
    WAIT2 --> READ
```

## 3. Pump-Control State Diagram

```mermaid
stateDiagram-v2
    [*] --> PUMP_OFF : Boot (RELAY_PIN = HIGH / OFF)
    PUMP_OFF --> PUMP_ON : level <= 90% AND cooldown elapsed\nAND corrected > 23.0 cm
    PUMP_OFF --> COOLDOWN_WAIT : level <= 90% AND\n(millis - lastPumpStopTime < MIN_PUMP_OFF_MS)
    COOLDOWN_WAIT --> PUMP_ON : Cooldown elapsed AND level <= 90%
    COOLDOWN_WAIT --> PUMP_OFF : level > 90%
    PUMP_ON --> PUMP_OFF : level >= 99% (Full)\nRecord lastPumpStopTime
    PUMP_ON --> OVERFILL_STOP : corrected <= 23.0 cm
    OVERFILL_STOP --> PUMP_OFF : Hard stop active (Green 200ms blink)
    PUMP_ON --> FAULT_STOP : consecutiveErrors >= 4
    COOLDOWN_WAIT --> FAULT_STOP : consecutiveErrors >= 4
    FAULT_STOP --> PUMP_OFF : Sensor recovers (valid batch)
```

## 4. Sensor Measurement & Calibration Process

```mermaid
flowchart LR
    TRIG["10 us TRIG Pulse (D9)"] --> ECHO["pulseIn(D11, HIGH, 30000 us)"]
    ECHO --> RANGE{"duration > 0 AND\n4.0 <= cm <= 300.0?"}
    RANGE -- No --> DROP["Discard Sample"]
    RANGE -- Yes --> STORE["Append to sampleBuffer[7]"]
    STORE --> COUNT{"7 attempts done?"}
    COUNT -- No --> DELAY["waitAndBlink(45 ms)"] --> TRIG
    COUNT -- Yes --> MINCHK{"validCount >= 5?"}
    MINCHK -- No --> ERR["Return -1.0"]
    MINCHK -- Yes --> SORT["Insertion Sort Ascending"]
    SORT --> TRIM["Drop 1 Lowest & 1 Highest\nAverage Middle Samples"]
    TRIM --> LIN["Linear Calibration\ncorrected = raw * 1.0481 + 1.0200"]
    LIN --> PCT["Level (%) = ((106 - corrected) / 82) * 100"]
```
