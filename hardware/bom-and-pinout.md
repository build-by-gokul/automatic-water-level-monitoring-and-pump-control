# Hardware Bill of Materials & Pinout History

## Bill of Materials

| Item | Specification | Qty | Status |
| :--- | :--- | :---: | :--- |
| Microcontroller | Arduino UNO (ATmega328P, 5 V) | 1 | Implemented |
| Ultrasonic Sensor | HC-SR04 (40 kHz, 5 V) | 1 | Implemented |
| Relay Module | 5 V Single-Channel Active-LOW Relay Module | 1 | Implemented (bench) |
| Status LEDs | 5 mm Red, Yellow, Green | 3 | Implemented |
| Resistors | 220 Ω–330 Ω (LED current limiting) | 3 | Standard requirement |
| Power Supply | Isolated 5 V 2 A USB adapter or 9 V 1 A DC barrel adapter | 1 | Required for standalone operation |
| Buzzer | Active/Passive 5 V Buzzer (replacement purchased) | 1 | Not wired in current firmware |
| Test Pump Reference | 0.5 HP 230 V AC Single-Phase Self-Priming Monoblock Pump | 1 | Bench load reference |
| Industrial Pump Interface | 30 A Opto-Relay / AC-3 Contactor + Thermal OLR + RC Snubber + NC Float Switch | 1 set | Planned for permanent AC/3-phase install |

## Pin Evolution Log

| Function | Earlier Prototype | Current Baseline (`v3.0`) | Reason for Change |
| :--- | :---: | :---: | :--- |
| HC-SR04 `TRIG` | `D9` | `D9` | Unchanged |
| HC-SR04 `ECHO` | `D10` | `D11` | Physical rewiring during hardware debugging |
| Red LED | `D3` | `D3` | Unchanged |
| Yellow LED | `D4` | `D4` | Unchanged |
| Green LED | `D5` | `D5` | Unchanged |
| Relay `IN` | `D7` | `D6` | Consolidated onto `D6` after buzzer removal |
| Buzzer | `D6` | *None* | Removed from current firmware after hardware fault |
