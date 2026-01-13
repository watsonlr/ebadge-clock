#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_sntp.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "st7789.h"

static const char *TAG = "clock";

// WiFi event group
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;
#define MAX_RETRY 5

// Display handle
static st7789_handle_t display = NULL;

// Pin definitions for eBadge (based on typical ST7789 SPI setup)
#define PIN_MOSI    35
#define PIN_SCLK    36
#define PIN_CS      37
#define PIN_DC      40
#define PIN_RST     41
#define PIN_BL      42

// Time sync flag
static bool time_synced = false;

static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "Retry connecting to WiFi...");
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG, "Failed to connect to WiFi");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_WIFI_SSID,
            .password = CONFIG_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi initialization finished.");

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to SSID:%s", CONFIG_WIFI_SSID);
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "Failed to connect to SSID:%s", CONFIG_WIFI_SSID);
    } else {
        ESP_LOGE(TAG, "Unexpected event");
    }
}

static void time_sync_notification_cb(struct timeval *tv)
{
    ESP_LOGI(TAG, "Time synchronized!");
    time_synced = true;
}

static void initialize_sntp(void)
{
    ESP_LOGI(TAG, "Initializing SNTP");
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, CONFIG_SNTP_SERVER);
    esp_sntp_set_time_sync_notification_cb(time_sync_notification_cb);
    esp_sntp_init();
}

static void init_display(void)
{
    // Initialize SPI bus
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 320 * 240 * 2 + 8
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));

    // Configure ST7789 display
    st7789_config_t display_config = {
        .spi_host = SPI2_HOST,
        .pin_cs = PIN_CS,
        .pin_dc = PIN_DC,
        .pin_rst = PIN_RST,
        .pin_backlight = PIN_BL,
        .spi_speed_hz = 40 * 1000 * 1000,  // 40 MHz
        .width = 240,
        .height = 320,
        .rotation = 1  // Landscape mode (320x240)
    };

    esp_err_t ret = st7789_init(&display_config, &display);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize display: %s", esp_err_to_name(ret));
        return;
    }

    ESP_LOGI(TAG, "Display initialized");
    
    // Clear screen to black
    st7789_fill_screen(display, ST7789_BLACK);
}

// Draw large digit (simplified 7-segment style)
static void draw_digit(int x, int y, int digit, uint16_t color)
{
    const int w = 30;  // Segment width
    const int h = 8;   // Segment thickness
    const int gap = 4; // Gap between segments
    
    // Define segments for each digit (a, b, c, d, e, f, g)
    const bool segments[10][7] = {
        {1,1,1,1,1,1,0}, // 0
        {0,1,1,0,0,0,0}, // 1
        {1,1,0,1,1,0,1}, // 2
        {1,1,1,1,0,0,1}, // 3
        {0,1,1,0,0,1,1}, // 4
        {1,0,1,1,0,1,1}, // 5
        {1,0,1,1,1,1,1}, // 6
        {1,1,1,0,0,0,0}, // 7
        {1,1,1,1,1,1,1}, // 8
        {1,1,1,1,0,1,1}  // 9
    };
    
    if (digit < 0 || digit > 9) return;
    
    // Draw segments
    // Segment a (top)
    if (segments[digit][0]) st7789_fill_rect(display, x+gap, y, w, h, color);
    // Segment b (top right)
    if (segments[digit][1]) st7789_fill_rect(display, x+w+gap, y+gap, h, w, color);
    // Segment c (bottom right)
    if (segments[digit][2]) st7789_fill_rect(display, x+w+gap, y+w+gap*2, h, w, color);
    // Segment d (bottom)
    if (segments[digit][3]) st7789_fill_rect(display, x+gap, y+w*2+gap*2, w, h, color);
    // Segment e (bottom left)
    if (segments[digit][4]) st7789_fill_rect(display, x, y+w+gap*2, h, w, color);
    // Segment f (top left)
    if (segments[digit][5]) st7789_fill_rect(display, x, y+gap, h, w, color);
    // Segment g (middle)
    if (segments[digit][6]) st7789_fill_rect(display, x+gap, y+w+gap, w, h, color);
}

static void draw_colon(int x, int y, uint16_t color)
{
    const int size = 8;
    const int spacing = 20;
    st7789_fill_rect(display, x, y + spacing, size, size, color);
    st7789_fill_rect(display, x, y + spacing * 2 + size, size, size, color);
}

static void display_time_task(void *pvParameter)
{
    char strftime_buf[64];
    time_t now;
    struct tm timeinfo;
    
    // Wait for time sync
    while (!time_synced) {
        ESP_LOGI(TAG, "Waiting for time sync...");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    
    ESP_LOGI(TAG, "Starting clock display");
    
    // Set timezone
    setenv("TZ", CONFIG_TIMEZONE, 1);
    tzset();
    
    int last_sec = -1;
    
    while (1) {
        time(&now);
        localtime_r(&now, &timeinfo);
        
        // Only update display when seconds change
        if (timeinfo.tm_sec != last_sec) {
            last_sec = timeinfo.tm_sec;
            
            // Clear screen
            st7789_fill_screen(display, ST7789_BLACK);
            
            // Calculate positions for centered display
            // Digit width: 38 pixels (30 + 8), Colon width: 16 pixels
            // Total: 6 digits * 38 + 2 colons * 16 = 260 pixels
            int start_x = (320 - 260) / 2;
            int start_y = (240 - 68) / 2; // 68 = height of digit
            
            int x = start_x;
            
            // Hours
            int hours = timeinfo.tm_hour;
            draw_digit(x, start_y, hours / 10, ST7789_GREEN);
            x += 38;
            draw_digit(x, start_y, hours % 10, ST7789_GREEN);
            x += 38;
            
            // Colon
            draw_colon(x + 4, start_y, ST7789_WHITE);
            x += 16;
            
            // Minutes
            int minutes = timeinfo.tm_min;
            draw_digit(x, start_y, minutes / 10, ST7789_CYAN);
            x += 38;
            draw_digit(x, start_y, minutes % 10, ST7789_CYAN);
            x += 38;
            
            // Colon
            draw_colon(x + 4, start_y, ST7789_WHITE);
            x += 16;
            
            // Seconds
            int seconds = timeinfo.tm_sec;
            draw_digit(x, start_y, seconds / 10, ST7789_YELLOW);
            x += 38;
            draw_digit(x, start_y, seconds % 10, ST7789_YELLOW);
            
            strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
            ESP_LOGI(TAG, "Current time: %s", strftime_buf);
        }
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "WiFi Clock starting...");
    
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Initialize display
    init_display();
    
    // Show "Connecting..." message
    st7789_fill_screen(display, ST7789_BLACK);
    
    // Initialize WiFi
    wifi_init_sta();
    
    // Initialize SNTP
    initialize_sntp();
    
    // Create display task
    xTaskCreate(&display_time_task, "display_time", 4096, NULL, 5, NULL);
}
