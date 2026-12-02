# HC-SR04 Calibration & Filtering Documentation

## 1. Tank Geometry (Confirmed Physical Reference)

- **Full / Overfill mark (100%):** `24.0 cm` from HC-SR04 transducer face
- **Midpoint (50%):** `65.0 cm`
- **Low / Empty mark (0%):** `106.0 cm`
- **Usable water height:** `82.0 cm` (corrected from an early ~84 cm estimate)

## 2. Raw Measurement Datasets & Error Analysis

Using `distance = duration * 0.0343 / 2.0`:

| Test ID | Actual Distance | Samples (n) | Mean Raw Reading | Error (cm) | Error (%) | Actual / Raw Ratio |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| Test 3 | `50.00 cm` | 7 | `47.08 cm` | `-2.92 cm` | `-5.83%` | `1.0619` |
| Test 4 | `80.00 cm` | 7 | `75.35 cm` | `-4.65 cm` | `-5.81%` | `1.0617` |
| Test 2 | `106.00 cm` | 6 | `100.52 cm` | `-5.48 cm` | `-5.17%` | `1.0546` |
| Test 1 | `115.00 cm` | 7 | `109.17 cm` | `-5.83 cm` | `-5.07%` | `1.0534` |
| Test 5 (Raw diag.) | `106.00 cm` | 13 | `101.52 cm` | `-4.48 cm` | `-4.22%` | `1.0441` |

### Root Causes Identified

1. **Ambient Speed of Sound:** `0.0343 cm/µs` assumes dry air at 20 °C. At 30–35 °C in humid tank air, sound travels 2–3.2% faster, shortening echo return time and under-reporting distance.
2. **Timing & Resonator Tolerance:** Arduino UNO ceramic resonator drift (±0.5%) and HC-SR04 internal clock variance contribute ~1–2% proportional error.
3. **Reference Plane & Alignment:** Transducer diaphragms sit recessed behind the front wire mesh; slight shifts in mounting angle or tape-measure plane explained the `1.00 cm` difference between Test 2 and Test 5 and the initial `1.86 cm` jitter at 24 cm.

## 3. Calibration Iterations & Discrepancies

| Iteration | Scale ($m$) | Offset ($b$) | Basis | Status |
| :--- | :---: | :---: | :--- | :--- |
| Nov 29 Two-Point | `1.0250` | `+3.5000` | `20→24 cm`, `100→106 cm` | Superseded |
| Provisional Multi-Point | `1.05094` | `+0.6004` | Tests 1–4 | Superseded (overshot at 105 cm raw → ~111 cm) |
| **Active Firmware (`v3.0`)** | **`1.0481`** | **`+1.0200`** | Midpoints of `21.00–22.86 cm` (`21.93`) and `99.84–100.50 cm` (`100.17`) | **Active & User-Confirmed Working** |
| Fine-Tuned Calculation | `1.0568` | `+0.4430` | Rigidly mounted steady logs (`22.29 cm`, `99.89 cm`) | Documented optional refinement |

## 4. Verified Endpoint Accuracy (`v3.0` Active Constants)

After rigidly mounting the sensor, 8 consecutive Serial Monitor logs confirmed:

- **At 24.0 cm actual:** `Raw: 22.28–22.31 cm` (avg `22.29 cm`) → **`Corrected: 24.37–24.40 cm` (`99.5%`)** | Error: `+0.38 cm`
- **At 106.0 cm actual:** `Raw: 99.87–99.91 cm` (avg `99.89 cm`) → **`Corrected: 105.69–105.73 cm` (`0.4%`)** | Error: `-0.29 cm`
- **At 65.0 cm midpoint:** *Not yet physically verified in logs.*

## 5. Signal Filtering (Trimmed Mean vs. Median)

Each cycle collects `7` pings (`45 ms` spacing), sorts valid readings ascending, discards `1` lowest and `1` highest sample (`TRIM_COUNT = 1`), and averages the remaining `3–5` middle values. This eliminates single-ping multipath reflections while smoothing quantization jitter better than a single-value median.
