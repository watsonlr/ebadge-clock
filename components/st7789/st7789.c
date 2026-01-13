/**
 * ST7789 TFT Display Driver Implementation
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "st7789.h"

static const char *TAG = "st7789";

// ST7789 Commands
#define ST7789_NOP        0x00
#define ST7789_SWRESET    0x01
#define ST7789_RDDID      0x04
#define ST7789_RDDST      0x09
#define ST7789_SLPIN      0x10
#define ST7789_SLPOUT     0x11
#define ST7789_PTLON      0x12
#define ST7789_NORON      0x13
#define ST7789_INVOFF     0x20
#define ST7789_INVON      0x21
#define ST7789_DISPOFF    0x28
#define ST7789_DISPON     0x29
#define ST7789_CASET      0x2A
#define ST7789_RASET      0x2B
#define ST7789_RAMWR      0x2C
#define ST7789_RAMRD      0x2E
#define ST7789_PTLAR      0x30
#define ST7789_COLMOD     0x3A
#define ST7789_MADCTL     0x36

// MADCTL bits
#define ST7789_MADCTL_MY  0x80
#define ST7789_MADCTL_MX  0x40
#define ST7789_MADCTL_MV  0x20
#define ST7789_MADCTL_ML  0x10
#define ST7789_MADCTL_RGB 0x00
#define ST7789_MADCTL_BGR 0x08
#define ST7789_MADCTL_MH  0x04

// Display context structure
typedef struct {
    spi_device_handle_t spi;
    int pin_dc;
    int pin_rst;
    int pin_backlight;
    uint16_t width;
    uint16_t height;
    uint8_t rotation;
} st7789_context_t;

// Helper function to send command
static esp_err_t st7789_send_cmd(st7789_context_t *ctx, uint8_t cmd)
{
    gpio_set_level(ctx->pin_dc, 0);  // Command mode
    
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &cmd,
        .flags = 0,
    };
    
    return spi_device_polling_transmit(ctx->spi, &t);
}

// Helper function to send data
static esp_err_t st7789_send_data(st7789_context_t *ctx, const uint8_t *data, int len)
{
    if (len == 0) return ESP_OK;
    
    gpio_set_level(ctx->pin_dc, 1);  // Data mode
    
    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data,
        .flags = 0,
    };
    
    return spi_device_polling_transmit(ctx->spi, &t);
}

// Helper to send command with data
static esp_err_t st7789_send_cmd_data(st7789_context_t *ctx, uint8_t cmd, const uint8_t *data, int len)
{
    esp_err_t ret = st7789_send_cmd(ctx, cmd);
    if (ret != ESP_OK) return ret;
    
    if (len > 0 && data != NULL) {
        return st7789_send_data(ctx, data, len);
    }
    
    return ESP_OK;
}

// Set address window for drawing
static esp_err_t st7789_set_addr_window(st7789_context_t *ctx, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t data[4];
    
    // Column address set
    data[0] = (x0 >> 8) & 0xFF;
    data[1] = x0 & 0xFF;
    data[2] = (x1 >> 8) & 0xFF;
    data[3] = x1 & 0xFF;
    esp_err_t ret = st7789_send_cmd_data(ctx, ST7789_CASET, data, 4);
    if (ret != ESP_OK) return ret;
    
    // Row address set
    data[0] = (y0 >> 8) & 0xFF;
    data[1] = y0 & 0xFF;
    data[2] = (y1 >> 8) & 0xFF;
    data[3] = y1 & 0xFF;
    ret = st7789_send_cmd_data(ctx, ST7789_RASET, data, 4);
    if (ret != ESP_OK) return ret;
    
    // Write to RAM
    return st7789_send_cmd(ctx, ST7789_RAMWR);
}
// Draw bitmap with data already in big-endian RGB565 (MSB first)
esp_err_t st7789_draw_bitmap_be(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *data_be)
{
    if (!handle || !data_be) return ESP_ERR_INVALID_ARG;
    st7789_context_t *ctx = (st7789_context_t *)handle;

    if (x >= ctx->width || y >= ctx->height || w <= 0 || h <= 0) {
        return ESP_OK;
    }
    if (x + w > ctx->width) w = ctx->width - x;
    if (y + h > ctx->height) h = ctx->height - y;

    esp_err_t ret = st7789_set_addr_window(ctx, x, y, x + w - 1, y + h - 1);
    if (ret != ESP_OK) return ret;

    gpio_set_level(ctx->pin_dc, 1);

    uint32_t total_pixels = (uint32_t)w * (uint32_t)h;
    // For full-screen, try chunked approach; otherwise smaller chunks for sub-rectangles
    // ESP32 SPI hardware typically limits single polling transfers to ~4096 bytes
    const uint32_t CHUNK_PIXELS = 2048; // 4096 bytes per chunk
    uint32_t offset = 0;
    while (offset < total_pixels) {
        uint32_t cp = total_pixels - offset;
        if (cp > CHUNK_PIXELS) cp = CHUNK_PIXELS;
        spi_transaction_t t = {
            .length = cp * 16,
            .tx_buffer = data_be + offset,
            .flags = 0,
        };
        ret = spi_device_polling_transmit(ctx->spi, &t);
        if (ret != ESP_OK) return ret;
        offset += cp;
    }
    return ESP_OK;
}

esp_err_t st7789_init(const st7789_config_t *config, st7789_handle_t *handle)
{
    ESP_LOGI(TAG, "Initializing ST7789 display");
    
    // Allocate context
    st7789_context_t *ctx = calloc(1, sizeof(st7789_context_t));
    if (!ctx) {
        ESP_LOGE(TAG, "Failed to allocate memory for display context");
        return ESP_ERR_NO_MEM;
    }
    
    ctx->pin_dc = config->pin_dc;
    ctx->pin_rst = config->pin_rst;
    ctx->pin_backlight = config->pin_backlight;
    ctx->width = config->width;
    ctx->height = config->height;
    ctx->rotation = config->rotation;
    
    // Configure GPIO pins
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << ctx->pin_dc) | (1ULL << ctx->pin_rst),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));
    
    // Configure backlight if provided
    if (ctx->pin_backlight >= 0) {
        io_conf.pin_bit_mask = (1ULL << ctx->pin_backlight);
        ESP_ERROR_CHECK(gpio_config(&io_conf));
        gpio_set_level(ctx->pin_backlight, 0);  // Start with backlight off
    }
    
    // Add SPI device
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = config->spi_speed_hz,
        .mode = 0,
        .spics_io_num = config->pin_cs,
        .queue_size = 7,
        .pre_cb = NULL,
        .flags = SPI_DEVICE_NO_DUMMY,
    };
    
    esp_err_t ret = spi_bus_add_device(config->spi_host, &devcfg, &ctx->spi);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add SPI device: %s", esp_err_to_name(ret));
        free(ctx);
        return ret;
    }
    
    // Hardware reset
    gpio_set_level(ctx->pin_rst, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(ctx->pin_rst, 1);
    vTaskDelay(pdMS_TO_TICKS(120));
    
    // Software reset
    st7789_send_cmd(ctx, ST7789_SWRESET);
    vTaskDelay(pdMS_TO_TICKS(150));
    
    // Sleep out
    st7789_send_cmd(ctx, ST7789_SLPOUT);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Color mode: 16-bit color (RGB565)
    uint8_t color_mode = 0x55;
    st7789_send_cmd_data(ctx, ST7789_COLMOD, &color_mode, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Enable display inversion to correct color polarity
    st7789_send_cmd(ctx, ST7789_INVON);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Normal display mode
    st7789_send_cmd(ctx, ST7789_NORON);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Display on
    st7789_send_cmd(ctx, ST7789_DISPON);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Set rotation
    st7789_set_rotation(ctx, config->rotation);
    
    // Turn on backlight
    if (ctx->pin_backlight >= 0) {
        gpio_set_level(ctx->pin_backlight, 1);
    }
    
    ESP_LOGI(TAG, "ST7789 display initialized successfully");
    
    *handle = ctx;
    return ESP_OK;
}

esp_err_t st7789_free(st7789_handle_t handle)
{
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    st7789_context_t *ctx = (st7789_context_t *)handle;
    
    // Turn off display
    st7789_send_cmd(ctx, ST7789_DISPOFF);
    st7789_send_cmd(ctx, ST7789_SLPIN);
    
    // Turn off backlight
    if (ctx->pin_backlight >= 0) {
        gpio_set_level(ctx->pin_backlight, 0);
    }
    
    // Remove SPI device
    spi_bus_remove_device(ctx->spi);
    
    free(ctx);
    return ESP_OK;
}

esp_err_t st7789_set_rotation(st7789_handle_t handle, uint8_t rotation)
{
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    st7789_context_t *ctx = (st7789_context_t *)handle;
    ctx->rotation = rotation % 4;
    
    uint8_t madctl = 0;
    
    switch (ctx->rotation) {
        case 0:  // Portrait
            // Revert to BGR color order to restore original scrolling asset colors
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MY | ST7789_MADCTL_BGR;
            ctx->width = 240;
            ctx->height = 320;
            break;
        case 1:  // Landscape
            madctl = ST7789_MADCTL_MY | ST7789_MADCTL_MV | ST7789_MADCTL_BGR;
            ctx->width = 320;
            ctx->height = 240;
            break;
        case 2:  // Portrait inverted
            madctl = ST7789_MADCTL_BGR;
            ctx->width = 240;
            ctx->height = 320;
            break;
        case 3:  // Landscape inverted
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MV | ST7789_MADCTL_BGR;
            ctx->width = 320;
            ctx->height = 240;
            break;
    }
    
    return st7789_send_cmd_data(ctx, ST7789_MADCTL, &madctl, 1);
}

esp_err_t st7789_fill_screen(st7789_handle_t handle, uint16_t color)
{
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    st7789_context_t *ctx = (st7789_context_t *)handle;
    return st7789_fill_rect(handle, 0, 0, ctx->width, ctx->height, color);
}

esp_err_t st7789_fill_rect(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    st7789_context_t *ctx = (st7789_context_t *)handle;
    
    // Boundary check
    if (x >= ctx->width || y >= ctx->height || w <= 0 || h <= 0) {
        return ESP_OK;
    }
    
    if (x + w > ctx->width) w = ctx->width - x;
    if (y + h > ctx->height) h = ctx->height - y;
    
    // Set address window
    esp_err_t ret = st7789_set_addr_window(ctx, x, y, x + w - 1, y + h - 1);
    if (ret != ESP_OK) return ret;
    
    // Prepare color data (convert to big-endian)
    uint16_t color_be = (color >> 8) | (color << 8);
    
    // Allocate buffer for one line
    uint16_t *line_buffer = malloc(w * sizeof(uint16_t));
    if (!line_buffer) {
        ESP_LOGE(TAG, "Failed to allocate line buffer");
        return ESP_ERR_NO_MEM;
    }
    
    // Fill line buffer with color
    for (int i = 0; i < w; i++) {
        line_buffer[i] = color_be;
    }
    
    gpio_set_level(ctx->pin_dc, 1);  // Data mode
    
    // Send line by line
    for (int i = 0; i < h; i++) {
        spi_transaction_t t = {
            .length = w * 16,
            .tx_buffer = line_buffer,
            .flags = 0,
        };
        ret = spi_device_polling_transmit(ctx->spi, &t);
        if (ret != ESP_OK) {
            free(line_buffer);
            return ret;
        }
    }
    
    free(line_buffer);
    return ESP_OK;
}

esp_err_t st7789_draw_pixel(st7789_handle_t handle, int16_t x, int16_t y, uint16_t color)
{
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    st7789_context_t *ctx = (st7789_context_t *)handle;
    
    if (x < 0 || x >= ctx->width || y < 0 || y >= ctx->height) {
        return ESP_OK;
    }
    
    esp_err_t ret = st7789_set_addr_window(ctx, x, y, x, y);
    if (ret != ESP_OK) return ret;
    
    uint16_t color_be = (color >> 8) | (color << 8);
    return st7789_send_data(ctx, (uint8_t *)&color_be, 2);
}

esp_err_t st7789_draw_hline(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, uint16_t color)
{
    return st7789_fill_rect(handle, x, y, w, 1, color);
}

esp_err_t st7789_draw_vline(st7789_handle_t handle, int16_t x, int16_t y, int16_t h, uint16_t color)
{
    return st7789_fill_rect(handle, x, y, 1, h, color);
}

esp_err_t st7789_set_backlight(st7789_handle_t handle, uint8_t brightness)
{
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    st7789_context_t *ctx = (st7789_context_t *)handle;
    
    if (ctx->pin_backlight < 0) {
        return ESP_ERR_NOT_SUPPORTED;
    }
    
    // Simple on/off control
    // For PWM control, you would need to configure LEDC here
    gpio_set_level(ctx->pin_backlight, brightness > 0 ? 1 : 0);
    
    return ESP_OK;
}

esp_err_t st7789_draw_bitmap(st7789_handle_t handle, int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *data)
{
    if (!handle || !data) return ESP_ERR_INVALID_ARG;

    st7789_context_t *ctx = (st7789_context_t *)handle;

    // Boundary check
    if (x >= ctx->width || y >= ctx->height || w <= 0 || h <= 0) {
        return ESP_OK;
    }

    if (x + w > ctx->width) w = ctx->width - x;
    if (y + h > ctx->height) h = ctx->height - y;

    // Set address window once for the whole bitmap
    esp_err_t ret = st7789_set_addr_window(ctx, x, y, x + w - 1, y + h - 1);
    if (ret != ESP_OK) return ret;

    uint32_t total_pixels = (uint32_t)w * (uint32_t)h;

    // Fast path: full-screen transfer using large chunks (ESP32 SPI hardware has max transfer limits)
    // The SPI driver typically supports up to SPI_MAX_DMA_LEN (4096 bytes default for polling mode)
    // For 320x240 RGB565 (153600 bytes), we chunk into multiple transactions to stay within hardware limits.
    // Using a static conversion buffer to avoid repeated malloc/free.
    if (w == ctx->width && h == ctx->height) {
        const uint32_t CHUNK_SIZE_PIXELS = 2048; // 4096 bytes per chunk, well under typical SPI_MAX_DMA_LEN
        static uint16_t *chunk_buf = NULL;
        static size_t chunk_capacity = 0;
        if (chunk_capacity < CHUNK_SIZE_PIXELS) {
            uint16_t *nb = (uint16_t*)malloc(CHUNK_SIZE_PIXELS * sizeof(uint16_t));
            if (!nb) {
                ESP_LOGE(TAG, "Full-frame chunk buffer alloc failed (%u pixels)", (unsigned)CHUNK_SIZE_PIXELS);
                return ESP_ERR_NO_MEM;
            }
            chunk_buf = nb;
            chunk_capacity = CHUNK_SIZE_PIXELS;
        }
        
        gpio_set_level(ctx->pin_dc, 1); // Data mode
        uint32_t offset = 0;
        while (offset < total_pixels) {
            uint32_t cp = total_pixels - offset;
            if (cp > CHUNK_SIZE_PIXELS) cp = CHUNK_SIZE_PIXELS;
            
            // Convert chunk (endian swap)
            for (uint32_t i = 0; i < cp; ++i) {
                uint16_t px = data[offset + i];
                chunk_buf[i] = (px >> 8) | (px << 8);
            }
            
            spi_transaction_t t = {
                .length = cp * 16, // bits
                .tx_buffer = chunk_buf,
                .flags = 0,
            };
            ret = spi_device_polling_transmit(ctx->spi, &t);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "SPI full-frame chunk transmit failed at offset %u: %s", (unsigned)offset, esp_err_to_name(ret));
                return ret;
            }
            offset += cp;
        }
        return ESP_OK;
    }

    // General path (sub-rectangles): use a reusable chunk buffer to minimize transactions
    const int CHUNK_SIZE_PIXELS = 4096; // 8KB chunk
    static uint16_t *conv_buf = NULL;
    static size_t conv_capacity = 0;
    if (conv_capacity < (size_t)CHUNK_SIZE_PIXELS) {
        uint16_t *new_buf = (uint16_t*)malloc(CHUNK_SIZE_PIXELS * sizeof(uint16_t));
        if (!new_buf) {
            ESP_LOGE(TAG, "Chunk buffer alloc failed (%d pixels)", CHUNK_SIZE_PIXELS);
            return ESP_ERR_NO_MEM;
        }
        conv_buf = new_buf;
        conv_capacity = CHUNK_SIZE_PIXELS;
    }

    gpio_set_level(ctx->pin_dc, 1);  // Data mode
    uint32_t offset = 0;
    while (offset < total_pixels) {
        uint32_t chunk_pixels = total_pixels - offset;
        if (chunk_pixels > (uint32_t)CHUNK_SIZE_PIXELS) chunk_pixels = (uint32_t)CHUNK_SIZE_PIXELS;
        for (uint32_t i = 0; i < chunk_pixels; ++i) {
            uint16_t px = data[offset + i];
            conv_buf[i] = (px >> 8) | (px << 8);
        }
        spi_transaction_t t = {
            .length = chunk_pixels * 16,
            .tx_buffer = conv_buf,
            .flags = 0,
        };
        ret = spi_device_polling_transmit(ctx->spi, &t);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "SPI transmit failed at pixel offset %u: %s", (unsigned)offset, esp_err_to_name(ret));
            return ret;
        }
        offset += chunk_pixels;
    }
    return ESP_OK;
}
