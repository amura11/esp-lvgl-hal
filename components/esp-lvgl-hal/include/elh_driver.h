#pragma once

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "elh_transport.h"

typedef enum {
    SCREEN_COLOR_ORDER_RGB,  // Red-Green-Blue
    SCREEN_COLOR_ORDER_BGR,  // Blue-Green-Red
    SCREEN_COLOR_ORDER_GRB,  // Green-Red-Blue
    SCREEN_COLOR_ORDER_GBR,  // Green-Blue-Red
    SCREEN_COLOR_ORDER_RBG,  // Red-Blue-Green
    SCREEN_COLOR_ORDER_BRG   // Blue-Red-Green
} elh_color_order_t;

typedef enum {
    SCREEN_COLOR_FORMAT_RGB565,      // 16-bit: R5-G6-B5
    SCREEN_COLOR_FORMAT_RGB666,      // 18-bit: R6-G6-B6 (packed or padded)
    SCREEN_COLOR_FORMAT_RGB888,      // 24-bit: R8-G8-B8
    SCREEN_COLOR_FORMAT_MONOCHROME,  // 1-bit B/W displays
    SCREEN_COLOR_FORMAT_RGB332,      // 8-bit: R3-G3-B2
    SCREEN_COLOR_FORMAT_RGB444       // 12-bit: R4-G4-B4
} elh_color_format_t;

typedef enum {
    ELH_ROTATION_0   = 0,   // Portrait           (default, 0°)
    ELH_ROTATION_90  = 1,   // Landscape          (90° clockwise)
    ELH_ROTATION_180 = 2,   // Inverted Portrait  (180°)
    ELH_ROTATION_270 = 3,   // Inverted Landscape (270° clockwise)
} elh_rotation_t;

typedef struct elh_driver_t {
    esp_err_t (*initialize)(const struct elh_driver_t *driver);
    esp_err_t (*reset)(const struct elh_driver_t *driver);

    esp_err_t (*set_rotation)(const struct elh_driver_t *driver, uint8_t rotation);
    esp_err_t (*set_window)(const struct elh_driver_t *driver, uint16_t column_start, uint16_t row_start, uint16_t column_end, uint16_t row_end);

    esp_err_t (*write_pixels)(const struct elh_driver_t *driver, const void *pixel_data, size_t data_length);

    const elh_transport_t *transport;
    uint16_t screen_width;
    uint16_t screen_height;
    elh_color_order_t color_order;
    elh_color_format_t color_format;
    elh_rotation_t rotation;
} elh_driver_t;