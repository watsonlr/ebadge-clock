/**
 * @file board_pins.h
 * @brief BYUI Name Badge Board Pin Definitions
 * 
 * Defines all GPIO pins for the BYUI e-badge hardware using gpio_num_t types
 * for better type safety with ESP-IDF GPIO functions.
 */

#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

// Joystick ADC pins
#define PIN_JOY_X           GPIO_NUM_2
#define PIN_JOY_Y           GPIO_NUM_1

// Minibadge connector
#define PIN_MINIBADGE_CLK   GPIO_NUM_12

// Direction buttons (D-pad)
#define PIN_BTN_RIGHT       GPIO_NUM_13
#define PIN_BTN_LEFT        GPIO_NUM_14
#define PIN_BTN_DOWN        GPIO_NUM_15
#define PIN_BTN_UP          GPIO_NUM_16

// Action buttons
#define PIN_BTN_B           GPIO_NUM_17
#define PIN_BTN_A           GPIO_NUM_18

// I2C pins
#define PIN_SCL             GPIO_NUM_21
#define PIN_SDA             GPIO_NUM_47

// RGB LED PWM pins
#define PIN_RED             GPIO_NUM_38
#define PIN_GREEN           GPIO_NUM_39
#define PIN_BLUE            GPIO_NUM_40

// Status LED
#define PIN_LED             GPIO_NUM_41

// Buzzer/Speaker
#define PIN_BUZZER          GPIO_NUM_42

// UART pins
#define PIN_TX              GPIO_NUM_43
#define PIN_RX              GPIO_NUM_44

// TFT Display SPI pins
#define TFT_CS              GPIO_NUM_33
#define TFT_DC              GPIO_NUM_37
#define TFT_RST             GPIO_NUM_48
#define TFT_MOSI            GPIO_NUM_35
#define TFT_SCLK            GPIO_NUM_36
#define TFT_MISO            GPIO_NUM_34

// SD Card SPI
#define SD_CS               GPIO_NUM_26

// Display dimensions
#define TFT_WIDTH           240
#define TFT_HEIGHT          320

// SPI Host (shared between TFT and SD)
#define SPI_HOST_DISPLAY    SPI2_HOST

#ifdef __cplusplus
}
#endif

#endif // BOARD_PINS_H
