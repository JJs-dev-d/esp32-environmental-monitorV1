# TerraSense-EW (v8.6) — Autonomous Wildfire & Environmental Monitoring Node

![Hardware](https://img.shields.io/badge/Hardware-ESP32--S3%20%7C%20LoRa%20868MHz-blue)
![Sensors](https://img.shields.io/badge/Sensors-SPS30%20%7C%20BME688%20%7C%20Soil-green)
![Enclosure](https://img.shields.io/badge/Enclosure-IP67%20Monoblock%20v8.6-lightgrey)
![Status](https://img.shields.io/badge/Stage-Hardware%20Frozen%20%7C%20R%26D%20Firmware-orange)

**TerraSense-EW** is an ultra-low-power, solar-autonomous IoT firmware and hardware platform engineered for early wildfire detection and environmental telemetry in off-grid forests, grazing lands, and open spaces. Built around an **ESP32-S3** and an **868 MHz LoRa (TCXO)** transceiver inside a unified **All-in-One Monoblock** steel pole assembly, it detects incipient smoke, combustion gases, micro-climate shifts, and sub-surface soil dryness minutes after ignition.

---

### Key System Architecture & Capabilities
* **Multi-Modal Fire & Smoke Fusion:** Combines optical particulate sensing (`Sensirion SPS30` PM1.0/2.5/10) with MOX gas, temperature, humidity, and barometric pressure telemetry (`Bosch BME688`) to detect early-stage smoke while rejecting dust and fog false alarms.
* **Sub-Surface Soil Telemetry (Zero Exposed Wires):** Reads root-zone capacitive soil moisture (`35–45 cm` depth) routed internally through the hollow galvanized steel pole—eliminating rodent damage, UV degradation, and external conduits.
* **Meteorological Sync & Single-Reference Wind Offset Mapping:** Synchronizes node telemetry with regional meteorological data and maps local smoke-plume propagation and arrival time-deltas against a **single central ultrasonic wind sensor** located at the base station/settlement—achieving accurate fire-front triangulation without per-pole anemometers.
* **Ultra-Low-Power Duty Cycle:** Hardware watchdog (`TPL5010`), switched sensor power rails (`TPS22918`), deep-sleep baseline (`~22 mW` avg), and adaptive sampling triggered by VOC/PM anomalies.

---

### Hardware Specifications (`v8.6` Monoblock)

| Subsystem | Component / Specification |
| :--- | :--- |
| **MCU** | ESP32-S3 (Dual-Core Xtensa LX7, Ultra-Low-Power Deep Sleep) |
| **RF Transceiver** | NiceRF LoRa1262-TCXO (`868 MHz`, `+14 dBm` TX, `868 MHz` Stubby Antenna) |
| **Particulate Sensor** | Sensirion SPS30 (`35°` downward-angled chamber, `316` SS insect mesh) |
| **Gas & Climate** | Bosch BME688 (VOC / Gas Scanner, Temp, RH, Barometric Pressure) |
| **Soil Moisture** | Capacitive dielectric probe (hollow-pole internal routing, epoxy sensing windows) |
| **Power System** | `6V / 2W` Monocrystalline Solar Panel (`40°` cap) + `3.2V LiFePO4 26650` + Buck MPPT |
| **Enclosure** | `Ø115 mm` 4-Module UV-Stabilized White ASA (`IP67` electronics core, Twist-Lock base) |

---

### Repository Structure
```text
├── firmware/           # ESP32-S3 PlatformIO / C++ embedded source code
│   ├── include/        # Pin definitions, LoRa packet structs & thresholds
│   └── src/            # Deep-sleep state machine, sensor drivers & LoRa TX/RX
├── hardware/           # PCB schematics, BOM (v8.6) & power budget analysis
├── cad/                # Modular enclosure dimensions (MOD-1 to MOD-4)
└── docs/               # System architecture, field deployment & calibration guides
