# NLD — Neodymium Lathe Digital Counter ⚙️🔴

[![License: MIT](https://img.shields.io/badge/License-MIT-00f0ff.svg)](https://opensource.org/licenses/MIT)
[![Platform: ESP32](https://img.shields.io/badge/MCU-ESP32%20Dual--Core-10b981.svg)](https://www.espressif.com/)
[![Sensor: A3144 Hall](https://img.shields.io/badge/Sensor-A3144%20Hall%20%2B%20N52-ef4444.svg)](#hardware-architecture--bill-of-materials)
[![Display: LCD 16x2](https://img.shields.io/badge/Display-HD44780%2016x2%20I2C-3b82f6.svg)](#wiring--pinout)

> **Open-Source Non-Contact Magnetic Spindle Revolution Counter & Live Tachometer (RPM) for Mechanical Lathes.**  
> *Contador de Giros e Tacômetro Digital sem Contato para Tornos Mecânicos baseado em ESP32, Sensor Hall e Imã de Neodímio.*

🔗 **Official Repository:** [https://github.com/allyxzs/nld-lathe-spindle-counter](https://github.com/allyxzs/nld-lathe-spindle-counter)

---

## 🌐 Overview (English)

**NLD (Neodymium Lathe Digital Counter)** is a high-precision, zero-friction telemetry system designed to count cumulative spindle revolutions (**TURNS**) and compute live rotational speed (**RPM**) on metalworking lathes—crucial for coil winding, precision threading, and spindle speed verification.

### Key Engineering Features
- **Zero Mechanical Wear:** Uses a chuck-mounted **N52 Neodymium magnet** passing **2.5 mm** beneath a stationary **A3144 Hall Effect sensor**.
- **Sub-2µs Hardware Interrupt Capture:** Runs on an **ESP32 Dual-Core** microcontroller using `IRAM_ATTR` hardware interrupts (`FALLING` edge), ensuring **0% missed revolutions** even while refreshing the I2C LCD.
- **High-Power Red Strobe with Adaptive Timing:** Emits a synchronized high-intensity **RED light pulse** on every revolution, automatically scaling pulse duration (`28 ms` to `90 ms`) at high RPM so flashes never blur together.
- **Real-Time 16x2 I2C LCD Readout:** Displays `TURNS: 00000` and `RPM: 000 [PULSE!/ACTIVE]` with an exponential moving-average filter.
- **Interactive 3D CAD Web Simulation Included:** Open `simulation_3d/index.html` in any browser to explore the complete 3D lathe assembly, magnetic flux, oscilloscope waveform, and exploded view.

---

## 🇧🇷 Visão Geral (Português)

O **NLD (Neodymium Lathe Digital Counter)** é um sistema de telemetria aberto e sem contato físico projetado para contar os giros acumulados da placa (**TURNS**) e calcular a rotação em tempo real (**RPM**) em tornos mecânicos.

### Destaques do Projeto
- **Sensoriamento Sem Contato (Gap de 2,5 mm):** O imã de neodímio N52 fica fixado na placa do torno, enquanto o sensor Hall A3144 permanece estacionário em um suporte superior, conectado por fiação blindada até o painel.
- **Pulso de Luz Vermelho de Alta Potência:** A cada volta da placa, o sistema dispara um pulso luminoso vermelho intenso e registra instantaneamente a contagem no painel LCD 16x2.
- **Calibração para Alta Velocidade:** Algoritmo por interrupção de hardware no ESP32 com tempo de pulso dinâmico que evita perda de giros ou borrão luminoso em rotações elevadas (10 a 300+ RPM).
- **Alimentação Autônoma:** Operação portátil com bateria recarregável Li-Ion 18650 (3,7V) integrada ao gabinete.

---

## 📂 Repository Structure

```text
nld-lathe-spindle-counter/
├── firmware/
│   └── nld_spindle_counter/
│       ├── nld_spindle_counter.ino     # Main ESP32 Arduino / FreeRTOS Firmware
│       └── config.h                    # GPIO Pinout & Strobe Calibration Constants
├── hardware/
│   ├── BOM.csv                         # Complete Bill of Materials (CSV Spreadsheet)
│   ├── WIRING_GUIDE.md                 # Pinout Table, ASCII Schematic & Air-Gap Guide
│   └── cad_stl/                        # 3D Printable Mounts (STL)
│       ├── nld_hall_sensor_bracket.stl
│       ├── nld_chuck_magnet_holder.stl
│       └── nld_control_panel_enclosure.stl
├── simulation_3d/
│   └── index.html                      # Interactive Three.js 3D Lathe CAD Visualizer
├── docs/
│   └── CALIBRATION_AND_THEORY.md       # Interrupt Math & High-Speed Strobe Equations
├── platformio.ini                      # PlatformIO Build Configuration
├── LICENSE                             # MIT Open-Source License
└── README.md                           # Project Documentation
```

---

## 🛠️ Hardware Architecture & Bill of Materials

| # | Component | Model / Spec | Qty | Role |
| :-: | :--- | :--- | :-: | :--- |
| **1** | **Microcontroller** | ESP32 DevKit V1 (ESP-WROOM-32) | 1 | Captures falling-edge interrupts & drives I2C LCD |
| **2** | **Hall Sensor** | Allegro A3144 (or KY-003 Module) | 1 | Stationary magnetic switch (2.5 mm above chuck) |
| **3** | **Neodymium Magnet** | Grade N52 Cylinder (Ø8 mm × 4 mm) | 1 | Mounted on rotating lathe chuck perimeter |
| **4** | **LCD Display** | HD44780 16x2 LCD + PCF8574 I2C | 1 | Displays `TURNS` and live `RPM` |
| **5** | **Battery & Power** | 18650 Li-Ion 3.7V + TP4056 + 5V Boost | 1 | Standalone rechargeable power supply |
| **6** | **Red Strobe LED** | 5mm Ultra-Bright Red LED (625 nm) | 1 | Flashes on every spindle revolution |
| **7** | **Passives & Cable** | 10kΩ Pull-up, 220Ω LED Resistor, 3-Wire Cable | 1 set | Signal conditioning & flexible sensor harness |

*(See [`hardware/BOM.csv`](hardware/BOM.csv) and [`hardware/WIRING_GUIDE.md`](hardware/WIRING_GUIDE.md) for full details).*

---

## 🔌 Quick Wiring Reference

| Module Pin | ESP32 GPIO | Notes |
| :--- | :--- | :--- |
| **A3144 Hall `OUT`** | `GPIO 27` | Uses `10kΩ` pull-up resistor to `3.3V` (`FALLING` ISR) |
| **Red Strobe LED `(+)`** | `GPIO 25` | Connect via `220Ω` resistor to `GND` |
| **Reset Button** | `GPIO 26` | Active `LOW` (`INPUT_PULLUP`) to `GND` |
| **LCD I2C `SDA`** | `GPIO 21` | Standard ESP32 I2C SDA |
| **LCD I2C `SCL`** | `GPIO 22` | Standard ESP32 I2C SCL |
| **Battery Monitor** | `GPIO 34` | Optional 100k/100k voltage divider |

---

## 🚀 Getting Started (How to Flash & Publish)

### 1. Flashing the Firmware
**Using PlatformIO (Recommended):**
```bash
git clone https://github.com/allyxzs/nld-lathe-spindle-counter.git
cd nld-lathe-spindle-counter
pio run --target upload
pio device monitor
```

**Using Arduino IDE:**
1. Open `firmware/nld_spindle_counter/nld_spindle_counter.ino`.
2. Install the **ESP32 Board Package** and the `LiquidCrystal_I2C` library.
3. Select **DOIT ESP32 DEVKIT V1** and click **Upload**.

### 2. Running the 3D Interactive Simulation
Simply open `simulation_3d/index.html` in Chrome, Edge, or Firefox to test the 3D lathe chuck rotation, red laser pulse, digital oscilloscope, and exploded view.

---

## 📜 License

Distributed under the **MIT License**. See [`LICENSE`](LICENSE) for more information.
