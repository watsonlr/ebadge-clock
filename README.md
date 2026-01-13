# espif - ESP32-S3 Project

ESP-IDF project for the ESP32-S3-Mini-1-N8 module.

## Hardware Specifications

- **Processor**: ESP32-S3 (Xtensa dual-core 32-bit LX7 @ 240 MHz)
- **Module**: ESP32-S3-Mini-1-N8
- **Flash**: 8MB
- **PSRAM**: Available
- **WiFi**: 2.4 GHz 802.11b/g/n
- **Bluetooth**: Bluetooth 5 (LE)

## Prerequisites

- ESP-IDF v5.0 or later
- Python 3.8+
- CMake 3.16+
- Git

## Getting Started

### 1. Set up ESP-IDF

Follow the [ESP-IDF Getting Started Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/index.html) to install the ESP-IDF framework.

### 2. Set the Target

```bash
idf.py set-target esp32s3
```

### 3. Build the Project

```bash
idf.py build
```

### 4. Flash to Device

```bash
idf.py -p PORT flash
```

Replace `PORT` with your device's serial port (e.g., `/dev/ttyUSB0` on Linux, `COM3` on Windows).

### 5. Monitor Output

```bash
idf.py -p PORT monitor
```

Or combine flash and monitor:

```bash
idf.py -p PORT flash monitor
```

## Project Structure

```
espif/
├── CMakeLists.txt          # Top-level CMake configuration
├── main/
│   ├── CMakeLists.txt      # Component CMake configuration
│   └── main.c              # Main application code
├── sdkconfig.defaults      # Default SDK configuration for ESP32-S3
└── README.md               # This file
```

## Configuration

Default configuration is set for ESP32-S3 in `sdkconfig.defaults`. To customize:

```bash
idf.py menuconfig
```

## License

[Add your license here]
