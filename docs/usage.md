# WiFi Clock Usage Guide

## Configuration

Before building, configure your WiFi credentials using menuconfig:

```bash
idf.py menuconfig
```

Navigate to: **WiFi Clock Configuration**

Set the following:
- **WiFi SSID**: Your WiFi network name
- **WiFi Password**: Your WiFi password
- **SNTP Server**: NTP server (default: pool.ntp.org)
- **Timezone**: POSIX timezone string (default: MST7MDT,M3.2.0,M11.1.0 for Mountain Time)

### Common Timezone Strings

- **Pacific**: `PST8PDT,M3.2.0,M11.1.0`
- **Mountain**: `MST7MDT,M3.2.0,M11.1.0`
- **Central**: `CST6CDT,M3.2.0,M11.1.0`
- **Eastern**: `EST5EDT,M3.2.0,M11.1.0`
- **UTC**: `UTC0`

## GPIO Pin Configuration

The clock uses the following pins for the ST7789 display:

- **MOSI**: GPIO 35
- **SCLK**: GPIO 36
- **CS**: GPIO 37
- **DC**: GPIO 40
- **RST**: GPIO 41
- **Backlight**: GPIO 42

## Building and Flashing

```bash
# Set target (first time only)
idf.py set-target esp32s3

# Build the project
idf.py build

# Flash and monitor
idf.py -p PORT flash monitor
```

## Operation

1. On startup, the device will:
   - Initialize the ST7789 display
   - Connect to WiFi (shows black screen during connection)
   - Sync time from NTP server
   - Display the clock

2. The clock displays time in HH:MM:SS format:
   - Hours: Green
   - Minutes: Cyan
   - Seconds: Yellow
   - Colons: White

3. The display updates every second

4. Time is displayed in the configured timezone

## Troubleshooting

### Display shows nothing
- Check SPI pin connections
- Verify backlight is connected to GPIO 42
- Check power supply

### WiFi connection fails
- Verify SSID and password in menuconfig
- Check WiFi network is 2.4GHz (ESP32-S3 doesn't support 5GHz)
- Check signal strength

### Time not syncing
- Verify internet connection
- Check SNTP server setting
- Ensure firewall allows NTP (UDP port 123)

### Wrong timezone
- Update timezone string in menuconfig
- Rebuild and reflash the project
