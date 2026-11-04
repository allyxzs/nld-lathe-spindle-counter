# NLD Hardware Wiring & Schematic Guide

**Repository:** [https://github.com/allyxzs/nld-lathe-spindle-counter](https://github.com/allyxzs/nld-lathe-spindle-counter)

---

## 1. Complete Pinout Mapping (ESP32 DevKit V1)

| Peripheral / Module | Module Pin | ESP32 Pin | Wire Color (Standard) | Electrical Notes |
| :--- | :--- | :--- | :--- | :--- |
| **A3144 Hall Sensor** | `VCC` (Pin 1) | `3V3` or `5V` | Red | Accepts 4.5V–24V (use 10k pull-up to 3.3V on OUT) |
| **A3144 Hall Sensor** | `GND` (Pin 2) | `GND` | Black | Common ground with shielded cable drain wire |
| **A3144 Hall Sensor** | `OUT` (Pin 3) | `GPIO 27` | Yellow | Open-collector output; 10kΩ pull-up resistor to `3V3` |
| **16x2 LCD (I2C)** | `VCC` | `5V (VIN)` | Red | Requires 5V for crisp contrast on blue backlight |
| **16x2 LCD (I2C)** | `GND` | `GND` | Black | Common ground |
| **16x2 LCD (I2C)** | `SDA` | `GPIO 21` | Blue / Green | I2C Data line (built-in 4.7kΩ pull-up on backpack) |
| **16x2 LCD (I2C)** | `SCL` | `GPIO 22` | White / Yellow | I2C Clock line |
| **High-Power Red LED** | `Anode (+)` | `GPIO 25` | Red | Connect via `220Ω` current-limiting resistor |
| **High-Power Red LED** | `Cathode (-)` | `GND` | Black | Common ground |
| **Reset Pushbutton** | `Terminal A` | `GPIO 26` | Orange | Configured as `INPUT_PULLUP` (triggers on `LOW`) |
| **Reset Pushbutton** | `Terminal B` | `GND` | Black | Common ground |
| **18650 Battery Pack** | `5V Boost OUT+`| `VIN (5V)` | Red | Via SPST Master Power Switch |
| **18650 Battery Pack** | `5V Boost OUT-`| `GND` | Black | Common ground |

---

## 2. ASCII Wiring Diagram

```text
                       +-----------------------------------------+
                       |         18650 LI-ION BATTERY (3.7V)     |
                       +-------------------+---------------------+
                                           |
                                           v
                       +-----------------------------------------+
                       |   TP4056 CHARGER + 5V BOOST CONVERTER   |
                       +--------+-------------------------+------+
                                | +5V                     | GND
                                v                         v
  +-----------------------------+-------------------------+------+
  |                         VIN (5V)                     GND     |
  |                                                              |
  |                    ESP32 DEVKIT V1 (ESP-WROOM-32)            |
  |                                                              |
  |   GPIO 27 (ISR)     GPIO 25 (LED)     GPIO 21      GPIO 22   |
  +------+-------------------+---------------+------------+------+
         |                   |               |            |
         |        +----------+               | SDA        | SCL
         |        |                          v            v
         |     [220R]               +----------------------------+
         |        |                 |  PCF8574 I2C BACKPACK      |
         |        v                 |  HD44780 16x2 LCD DISPLAY  |
         |    (RED LED)             |  +----------------------+  |
         |        |                 |  | TURNS: 00124         |  |
         |       GND                |  | RPM:   060  [ACTIVE] |  |
         |                          |  +----------------------+  |
         +<--[10k Pull-Up]-- 3.3V   +----------------------------+
         |
         |  (Shielded 3-Wire Cable Harness)
         v
  +------+--------------------+
  |  OUT     VCC(5V)    GND   |
  |     A3144 HALL SENSOR     |  <-- Stationary on Lathe Bracket
  +---------------------------+
         :
         :  ~ 2.5 mm Air Gap (Non-Contact)
         :
  +---------------------------+
  |   [ N52 NEODYMIUM MAGNET ]|  <-- Rotating on Lathe Chuck Rim
  +---------------------------+
```

---

## 3. Mechanical Installation & Air Gap Calibration

1. **Magnet Polarity Orientation:** The A3144 unipolar Hall switch triggers when the **South (S)** pole of the N52 magnet faces the branded flat face of the TO-92 package (or the **North (N)** pole faces the back side). Test orientation before final epoxy or collar tightening.
2. **Air Gap Adjustment (2.0 mm to 3.0 mm):** Mount the stationary sensor bracket onto the lathe headstock. Adjust the vertical rod so the sensor tip clears the rotating magnet by **2.5 mm**.
3. **High-Speed Shielding:** Keep the 3-wire sensor cable away from VFD (Variable Frequency Drive) motor leads to prevent electromagnetic interference.
