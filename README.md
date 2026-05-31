# Smart Tank Level & Temperature Management System
### Industrial Instrumentation & Process Automation Prototype

## 📌 Project Overview
This project models a critical, closed-loop multi-variable process station designed to monitor and automate liquid tank containment. Mirroring petrochemical and refinery operations (e.g., Saudi Aramco, SABIC, Marafiq), the system handles continuous level measurements, thermal boundary tracking, automatic level replenishment control, and safety-critical asset isolation via hardware and software interlocks.

The firmware is developed in production-grade, modular C++ utilizing **PlatformIO** within the **Visual Studio Code** ecosystem and prototyped via **Wokwi** simulation profiles.

---

## 🛠️ System Architecture & Instrument Mapping
Following standard plant engineering topologies, the system assigns distinct tags and behaviors to its operational components:

- **Level Transmitter (LT-101):** Utilizes a continuous ultrasonic time-of-flight sensor mapping physical product dimensions into calibrated operational values.
- **Temperature Transmitter (TT-101):** Utilizes a dedicated environmental sensor monitoring process thermal metrics.
- **Local HMI Console (UI-101):** Upgraded 20x4 I2C liquid crystal display serving as the localized operator interface panel. 
- **Level Control Valve / Feed Pump (LCV-101):** High-current relay module acting as the final control element to actuate a fluid input line.
- **Emergency Shutdown Interlock (ESD-101):** Hardwired manual push-button designed to cleanly trigger immediate system lockouts.

---

## ⚙️ Implemented Automation & Safety Logic

### 1. Zero and Span Calibration (Signal Scaling)
Rather than raw data mapping, the firmware actively processes sensor inputs into standardized industrial percentages (0.0% to 100.0%) based on configurable tank geometry boundaries (`TANK_EMPTY = 400.0 cm`, `TANK_FULL = 20.0 cm`). Values are bound using strict logic constraints to eliminate out-of-bounds jitter.

### 2. Overfill Prevention via Deadband Control (Hysteresis)
To mitigate relay chatter and premature hardware fatigue caused by fluid surface turbulence or sloshing:
- The pump **engages (ON)** immediately as the process variable passes the low limit drop-point: `< 20.0%` (LO ALARM).
- The pump **isolates (OFF)** only when the level safely reaches the upper constraint: `> 80.0%` (HI ALARM).
- Between 20% and 80%, the system maintains its previous operational state.

### 3. Thermal Hazard Safety Interlock
The system prioritizes asset safety. If `TT-101` reports a process fluid temperature exceeding the critical threshold of **50.0°C**:
- The automation loops invoke a master **Emergency Shutdown (ESD)** override.
- The product feed pump (`LCV-101`) is forcibly de-energized.
- A localized audible hazard alert (Buzzer) is continuously pulsed, overriding standard operations.

### 4. Hardwired Emergency Stop (ESD)
The manual button (`ESD-101`) handles instantaneous signal isolation. Activating the E-Stop halts all automated filling tasks, forces the final control element to a fail-safe offline state, and shifts the HMI to a manual system lockout layout until physically unlatched.

---

## 📁 Repository Directory Map
- `src/main.cpp` - Optimized process logic script utilizing global data variables to mirror local and remote telemetry tracking.
- `platformio.ini` - Structural infrastructure and automated toolchain mapping with managed dependency strings.
- `diagram.json` - Physical components mapping and wiring coordinate definitions for local hardware rendering inside Wokwi.
- `wokwi.toml` - Execution environment paths for local compilation links.

---

## 🚀 How to Execute the Local Simulation
1. Ensure **Visual Studio Code** and the **Wokwi** extension are operational.
2. Clone this repository directly into your local machine environment.
3. Open `diagram.json`, invoke the Command Palette (`F1`), and select **`Wokwi: Start Simulation`**.
