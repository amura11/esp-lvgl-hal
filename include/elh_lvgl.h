#pragma once

#include "lvgl.h"
#include "esp_err.h"
#include "elh_driver.h"

/**
 * Create and initialize an LVGL display using the provided display driver
 * @param driver        Pointer to the initialized display driver
 * @param out_display   Output pointer set to the created lv_display_t on success
 * @return              ESP_OK on success, ESP_ERR_INVALID_ARG if arguments are NULL,
 *                      ESP_ERR_NO_MEM if display or buffer allocation fails
 */
esp_err_t elh_create_display(const elh_driver_t *driver, lv_display_t **out_display);
