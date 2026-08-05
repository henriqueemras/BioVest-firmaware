# BioVest-firmaware

ESP32-based C++/FreeRTOS firmware for **BioVest**: a wearable smart compression vest for real-time athlete physical & physiological telemetry monitoring.

---

## 📌 System Architecture Overview

The system features real-time data fusion across four key physiological & biomechanical domains:
1. **Cardiovascular (ECG)**: **AD8232** module sampled on `ADC1_CH6` (GPIO 34) with digital lead-off detection (`LO+` on GPIO 32, `LO-` on GPIO 33).
2. **Skin Temperature**: Medical-grade **MAX30205MTA** sensor ($0.1^\circ\text{C}$ accuracy) sampled via $I^2C$ (GPIO 21/22, Address `0x48`).
3. **Biomechanics & Motion** *(Planned)*: **BNO085** 9-axis IMU with built-in sensor fusion via $I^2C$.
4. **Location & Velocity** *(Planned)*: **Beitian BN-220** GPS at 10Hz via `UART1`/`Serial2` (GPIO 16/17).
5. **Hydration / Sweat Response** *(Planned)*: Galvanic Skin Response (**GSR**) voltage divider on `ADC1_CH7` (GPIO 35).
6. **Zero-Loss Storage** *(Planned)*: MicroSD SPI Datalogger using FreeRTOS `xQueue` Ring Buffers.

---

## 📁 Repository Structure

```
BioVest-firmaware/
├── CMakeLists.txt              # Root ESP-IDF CMake build configuration
├── sdkconfig.defaults          # Target defaults (ESP32 @ 240MHz)
├── platformio.ini              # PlatformIO environment configuration
├── README.md                   # Project documentation & pinout
└── main/
    ├── CMakeLists.txt          # Main component registration
    ├── main.cpp                # C++ FreeRTOS dual-core entry point
    └── drivers/                # Modular Per-Driver Subdirectories
        ├── ad8232/
        │   ├── ad8232.hpp      # AD8232 ECG Driver Header
        │   └── ad8232.cpp      # ADC1 4x oversampling implementation
        └── max30205/
            ├── max30205.hpp    # MAX30205 Temp Driver Header
            └── max30205.cpp    # I2C 16-bit 2's complement temperature decoder
```

---

## 🔌 Hardware Pinout Table (ESP32 38-Pin DevKit)

| Sensor / Periph | Module Pin | ESP32 Pin | Function / Description |
| :--- | :--- | :--- | :--- |
| **Power (Digital)** | VCC / VIN | 3.3V (LDO 1) | Dedicated 3.3V supply for ESP32 (AP2125K) |
| **Power (Sensors)** | VCC / VIN | 3.3V (LDO 2) | Dedicated clean 3.3V supply for sensors |
| **Ground** | GND | GND | Common System Ground |
| **AD8232 (ECG)** | OUTPUT | GPIO 34 (`ADC1_CH6`)| Clean analog cardiac waveform |
| | LO+ | GPIO 32 | Digital Lead-Off positive detection |
| | LO- | GPIO 33 | Digital Lead-Off negative detection |
| **MAX30205 (Temp)**| SDA | GPIO 21 | $I^2C$ Data (Shared with BNO085) |
| | SCL | GPIO 22 | $I^2C$ Clock (Shared with BNO085) |
| **GPS (BN-220)** | TX | GPIO 16 (RX2) | NMEA Serial input at 10Hz |
| | RX | GPIO 17 (TX2) | Serial output / commands |
| **IMU (BNO085)** | SDA / SCL | GPIO 21 / 22 | $I^2C$ Data / Clock |
| | INT | GPIO 4 | Frame ready interrupt |
| **Sweat (GSR)** | Analog Out | GPIO 35 (`ADC1_CH7`)| Voltage divider output ($470\,\text{k}\Omega$ + $100\,\text{nF}$) |
| **MicroSD SPI** | CS / SCK / MISO / MOSI | GPIO 5 / 18 / 19 / 23 | VSPI Bus |

---

## ⚙️ FreeRTOS Task Allocation

- **Core 1 (`sensor_task`)**: Runs high-frequency sensor polling loop at 100Hz (10ms interval using `vTaskDelayUntil()`). Samples ECG oversampling and reads MAX30205 temperature.
- **Core 0 (`telemetry_task`)**: Manages Bluetooth Low Energy (BLE) transmissions, datalogger queue dumps, and background communications without blocking sensor acquisition.

---

## 🚀 How to Build & Flash

### Option 1: Native ESP-IDF CLI (`idf.py`)

1. **Set target**:
   ```bash
   idf.py set-target esp32
   ```
2. **Build project**:
   ```bash
   idf.py build
   ```
3. **Flash & Monitor serial**:
   ```bash
   idf.py -p /dev/ttyUSB0 flash monitor
   ```

### Option 2: PlatformIO CLI / VS Code

1. **Build**:
   ```bash
   pio run
   ```
2. **Upload & Monitor**:
   ```bash
   pio run -t upload -t monitor
   ```
