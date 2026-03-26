#include "elh_lvgl.h"
#include "elh_driver.h"
#include <stdlib.h>
#include "utils/flow.h"

/**
 * Convert driver color format to LVGL color format
 */
static lv_color_format_t elh_driver_color_format_to_lv(elh_color_format_t driver_format)
{
    switch (driver_format)
    {
    case SCREEN_COLOR_FORMAT_RGB565:
        return LV_COLOR_FORMAT_RGB565;
    case SCREEN_COLOR_FORMAT_RGB666:
        return LV_COLOR_FORMAT_RGB888; // Use RGB888 as closest format
    case SCREEN_COLOR_FORMAT_RGB888:
        return LV_COLOR_FORMAT_RGB888;
    case SCREEN_COLOR_FORMAT_RGB332:
        return LV_COLOR_FORMAT_L8; // Use L8 as fallback for 8-bit
    case SCREEN_COLOR_FORMAT_RGB444:
        return LV_COLOR_FORMAT_RGB565; // Use RGB565 as closest format
    case SCREEN_COLOR_FORMAT_MONOCHROME:
        return LV_COLOR_FORMAT_I1;
    default:
        return LV_COLOR_FORMAT_RGB888;
    }
}

/**
 * Flush callback to write pixels to the display
 */
static void elh_display_flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *pixel_map)
{
    const elh_driver_t *driver = (const elh_driver_t *)lv_display_get_user_data(display);

    if (!driver || !driver->write_pixels)
    {
        lv_display_flush_ready(display);
        return;
    }

    if (driver->set_window)
    {
         driver->set_window(driver, area->x1, area->y1, area->x2, area->y2);
    }

    uint16_t width = area->x2 - area->x1 + 1;
    uint16_t height = area->y2 - area->y1 + 1;
    size_t data_length = (size_t)width * height * lv_color_format_get_size(lv_display_get_color_format(display));

    driver->write_pixels(driver, pixel_map, data_length);
    lv_display_flush_ready(display);
}

/**
 * Create and initialize an LVGL display using the provided driver
 * @param driver        Pointer to the display driver
 * @param out_display   Output pointer set to the created lv_display_t on success
 * @return              ESP_OK on success, ESP_ERR_INVALID_ARG if arguments are NULL,
 *                      ESP_ERR_NO_MEM if display or buffer allocation fails
 */
esp_err_t elh_create_display(const elh_driver_t *driver, lv_display_t **out_display)
{
    if (!driver || !out_display)
    {
        return ESP_ERR_INVALID_ARG;
    }

    lv_display_t *display = lv_display_create(driver->screen_width, driver->screen_height);
    if (!display)
    {
        return ESP_ERR_NO_MEM;
    }

    lv_color_format_t color_format = elh_driver_color_format_to_lv(driver->color_format);
    lv_display_set_color_format(display, color_format);

    uint32_t buffer_size = ((uint32_t)driver->screen_width * driver->screen_height * lv_color_format_get_size(color_format)) / 10;

    if (driver->transport->bind != NULL)
    {
        esp_err_t bind_result = driver->transport->bind(driver->transport, buffer_size);
        if (bind_result != ESP_OK)
        {
            lv_display_delete(display);
            return bind_result;
        }
    }

    uint8_t *buffer = malloc(buffer_size);
    if (!buffer)
    {
        lv_display_delete(display);
        return ESP_ERR_NO_MEM;
    }

    lv_display_set_buffers(display, buffer, NULL, buffer_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, elh_display_flush_cb);
    // Store driver pointer as user data for use in flush callback
    lv_display_set_user_data(display, (void *)(uintptr_t)driver);
    lv_display_set_default(display);

    *out_display = display;
    return ESP_OK;
}
