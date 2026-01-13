# ST7789 Display Driver

The eBadge uses an ST7789 TFT display controller. A full C driver implementation is available from the badge_demo_esp_idf project.

## Display Specifications
- **Controller**: ST7789
- **Resolution**: 240x320 pixels
- **Color Format**: RGB565 (16-bit)
- **Interface**: SPI
- **Features**: Hardware rotation, backlight control, optimized bitmap rendering

## Key Driver Functions

### Initialization
- `st7789_init()` - Initialize display with configuration
- `st7789_free()` - Clean up and release resources

### Display Control
- `st7789_set_rotation()` - Set display orientation (0-3)
- `st7789_set_backlight()` - Control backlight (on/off or PWM)

### Drawing Operations
- `st7789_fill_screen()` - Fill entire screen with color
- `st7789_fill_rect()` - Fill rectangle with color
- `st7789_draw_pixel()` - Draw single pixel
- `st7789_draw_hline()` / `st7789_draw_vline()` - Draw lines
- `st7789_draw_bitmap()` - Draw RGB565 bitmap (little-endian)
- `st7789_draw_bitmap_be()` - Draw RGB565 bitmap (big-endian)

## Configuration Structure

```c
typedef struct {
    spi_host_device_t spi_host;     // SPI host (SPI2_HOST or SPI3_HOST)
    int pin_cs;                     // Chip Select GPIO
    int pin_dc;                     // Data/Command GPIO
    int pin_rst;                    // Reset GPIO
    int pin_backlight;              // Backlight GPIO (-1 if unused)
    int spi_speed_hz;               // SPI clock speed
    uint16_t width;                 // Display width (240 or 320)
    uint16_t height;                // Display height (320 or 240)
    uint8_t rotation;               // Initial rotation (0-3)
} st7789_config_t;
```

## Performance Optimizations

The driver includes several optimizations:
- Chunked SPI transfers to stay within hardware limits
- Static buffers for full-screen updates to avoid malloc/free
- Separate functions for big-endian data (pre-converted assets)
- Efficient rectangle filling using line buffers

## Common Colors (RGB565)

```c
#define ST7789_BLACK       0x0000
#define ST7789_WHITE       0xFFFF
#define ST7789_RED         0xF800
#define ST7789_GREEN       0x07E0
#define ST7789_BLUE        0x001F
#define ST7789_CYAN        0x07FF
#define ST7789_MAGENTA     0xF81F
#define ST7789_YELLOW      0xFFE0
#define ST7789_ORANGE      0xFC00
```

## Source

Full driver source is available in: `c:\Users\lynn\Documents\Repositories\badge_demo_esp_idf\components\st7789\`

To integrate into this project, copy the st7789 component directory to `components/st7789/`.
