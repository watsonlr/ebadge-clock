## ESP-IDF ESP32-S3 Project

This is an ESP-IDF project targeting the ESP32-S3-Mini-1-N8 module.

### Target Specifications
- **Processor**: ESP32-S3 (Xtensa dual-core 32-bit LX7)
- **Module**: ESP32-S3-Mini-1-N8
- **Flash**: 8MB
- **PSRAM**: Available

### Development Guidelines
- Use ESP-IDF framework and tools
- Target is ESP32-S3
- Follow ESP-IDF coding conventions
- Use ESP-IDF build system (CMake-based)

### Build Commands
```bash
idf.py set-target esp32s3
idf.py build
idf.py -p PORT flash monitor
```
