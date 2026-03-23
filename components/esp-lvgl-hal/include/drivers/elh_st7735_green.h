#pragma once

#include "elh_driver_internal.h"
#include "drivers/elh_st7735_common.h"

typedef enum
{
    DEFAULT = 0,
    PIXEL_FIX = 1,        // Use if you get random pixels on two edge(s) of the screen
    PIXEL_FIX_128 = 2,    // Use if you get random pixels on edge(s) of the 128x128 screen
    ROTATION_FIX_128 = 3, // Use if you only get part of 128x128 screen in rotation 0 & 1
    ROTATION_FIX_160 = 4  // Use if you only get part of 128x80 screen in rotation 0 & 1
} elh_st7735_green_variant_t;

typedef struct elh_st7735_green_config_t
{
    uint16_t width;
    uint16_t height;
    uint8_t rotation;
    uint16_t x_offset;
    uint16_t y_offset;
    elh_color_order_t color_order;
    elh_color_format_t color_format;
    gpio_num_t reset_pin;
    elh_st7735_green_variant_t variant;
} elh_st7735_green_config_t;

typedef struct elh_st7735_green_driver_t
{
    elh_driver_t base;
    gpio_num_t reset_pin;
    uint16_t x_offset;
    uint16_t y_offset;
} elh_st7735_green_driver_t;


esp_err_t elh_st7735_green_create_driver(const elh_st7735_green_config_t *config, const elh_spi_transport_t *transport, elh_st7735_green_driver_t *driver);