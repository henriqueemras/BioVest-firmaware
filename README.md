# BioVest-firmaware

ESP32-based FreeRTOS firmware for **BioVest**: a smart sports telemetry vest featuring real-time ECG (AD8232), IMU (BNO085), GPS (BN-220), Body Temperature (MAX30205), and Sweat GSR data logging.

---

## Project Structure

```
BioVest-firmaware/
├── CMakeLists.txt              # Root ESP-IDF CMake configuration
├── sdkconfig.defaults          # Target settings (ESP32 @ 240MHz)
├── platformio.ini              # PlatformIO configuration
├── main/
│   ├── CMakeLists.txt          # Main component registration
│   └── main.cpp                # Dual-core C++ FreeRTOS entry point
└── README.md
```

---

## How to Build & Flash

### Option A: Using ESP-IDF CLI (`idf.py`)

1. **Set target**:
   ```bash
   idf.py set-target esp32
   ```
2. **Build firmware**:
   ```bash
   idf.py build
   ```
3. **Flash and monitor**:
   ```bash
   idf.py -p /dev/ttyUSB0 flash monitor
   ```

### Option B: Using PlatformIO (VS Code / CLI)

1. **Build**:
   ```bash
   pio run
   ```
2. **Upload & Monitor**:
   ```bash
   pio run -t upload -t monitor
   ```
