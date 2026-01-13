/**
 * ST7789 TFT Display Driver for ESP-IDF
 * Supports 240x320 resolution displays
 */

#ifndef ST7789_H
#define ST7789_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

// Color definitions (RGB565 format)
#define ST7789_BLACK       0x0000
#define ST7789_WHITE       0xFFFF
#define ST7789_RED         0xF800
#define ST7789_GREEN       0x07E0
#define ST7789_BLUE        0x001F
#define ST7789_CYAN        0x07FF
#define ST7789_MAGENTA     0xF81F
#define ST7789_YELLOW      0xFFE0
#define ST7789_ORANGE      0xFD20

// Display dimensions
#define ST7789_WIDTH       240
#define ST7789_HEIGHT      320

// Rotation values
#define ST7789_ROTATION_0   0
#define ST7789_ROTATION_90  1
#define ST7789_ROTATION_180 2
#define ST7789_ROTATION_270 3

// Configuration structure
typedef struct {
    spi_host_device_t spi_host;
    int pin_cs;
    int pin_dc;
    int pin_rst;
    int pin_backlight;
    int spi_speed_hz;
    uint16_t width;
    uint16_t height;
    uint8_t rotation;
} st7789_config_t;

// Display handle
typedef void* st7789_handle_t;

/**
 * @brief Initialize ST7789 display
 * 
 * @param config Pointer to configuration structure
 * @param handle Pointer to store display handle
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_init(const st7789_config_t *config, st7789_handle_t *handle);

/**
 * @brief Free ST7789 display resources
 * 
 * @param handle Display handle
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_free(st7789_handle_t handle);

/**
 * @brief Set display rotation
 * 
 * @param handle Display handle
 * @param rotation Rotation value (0-3)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_set_rotation(st7789_handle_t handle, uint8_t rotation);

/**
 * @brief Fill entire screen with a color
 * 
 * @param handle Display handle
 * @param color RGB565 color value
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_fill_screen(st7789_handle_t handle, uint16_t color);

/**
 * @brief Draw a pixel at specified coordinates
 * 
 * @param handle Display handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param color RGB565 color value
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_draw_pixel(st7789_handle_t handle, int16_t x, int16_t y, uint16_t color);

/**
 * @brief Fill a rectangle with a color
 * 
 * @param handle Display handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param w Width
 * @param h Height
 * @param color RGB565 color value
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_fill_rect(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);

/**
 * @brief Draw a horizontal line
 * 
 * @param handle Display handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param w Width
 * @param color RGB565 color value
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_draw_hline(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, uint16_t color);

/**
 * @brief Draw a vertical line
 * 
 * @param handle Display handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param h Height
 * @param color RGB565 color value
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_draw_vline(st7789_handle_t handle, int16_t x, int16_t y, int16_t h, uint16_t color);

/**
 * @brief Set backlight brightness
 * 
 * @param handle Display handle
 * @param brightness Brightness level (0-255)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_set_backlight(st7789_handle_t handle, uint8_t brightness);

/**
 * @brief Convert RGB888 to RGB565
 * 
 * @param r Red (0-255)
 * @param g Green (0-255)
 * @param b Blue (0-255)
 * @return uint16_t RGB565 color value
 */
static inline uint16_t st7789_color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

/**
 * @brief Draw a bitmap image
 * 
 * @param handle Display handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param w Width
 * @param h Height
 * @param data Pointer to RGB565 bitmap data
 * @return esp_err_t ESP_OK on success
 */
esp_err_t st7789_draw_bitmap(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *data);

/**
 * @brief Draw a bitmap image where the data is already big-endian RGB565 (MSB first).
 * This path avoids per-pixel byte swapping for maximum throughput.
 */
esp_err_t st7789_draw_bitmap_be(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *data_be);

#ifdef __cplusplus
}
#endif

#endif // ST7789_H
