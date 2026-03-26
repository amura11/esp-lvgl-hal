#include "elh_lvgl.h"
#include "elh_driver.h"
#include <stdlib.h>
#include "utils/flow.h"
#include "esp_log.h"

static const char *TAG = "elh_lvgl";

/**
 * Convert driver color format to LVGL color format
 */
static lv_color_format_t elh_driver_color_format_to_lv(elh_color_format_t driver_format)
{
    ESP_LOGD(TAG, "Converting driver color format %d to LVGL format", driver_format);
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
        ESP_LOGW(TAG, "Unknown color format %d, defaulting to RGB888", driver_format);
        return LV_COLOR_FORMAT_RGB888;
    }
}

/**
 * Flush callback to write pixels to the display
 */
static void elh_display_flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *pixel_map)
{
    ESP_LOGD(TAG, "Display flush callback: area (%d,%d) to (%d,%d)", area->x1, area->y1, area->x2, area->y2);
    const elh_driver_t *driver = (const elh_driver_t *)lv_display_get_user_data(display);

    if (!driver || !driver->write_pixels)
    {
        ESP_LOGW(TAG, "Display flush failed: invalid driver or write_pixels callback");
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
    ESP_LOGD(TAG, "Writing %d pixels (%ux%u) to display", data_length, width, height);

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
    ESP_LOGI(TAG, "Creating LVGL display...");
    if (!driver || !out_display)
    {
        ESP_LOGE(TAG, "Invalid arguments: driver=%p, out_display=%p", driver, out_display);
        return ESP_ERR_INVALID_ARG;
    }

    if(!lv_is_initialized())
    {
        ESP_LOGI(TAG, "LVGL not initialized, initializing...");
        lv_init();
    }
    else
    {
        ESP_LOGD(TAG, "LVGL already initialized");
    }

    ESP_LOGI(TAG, "Creating LVGL display object (%ux%u)", driver->screen_width, driver->screen_height);
    lv_display_t *display = lv_display_create(driver->screen_width, driver->screen_height);
    if (!display)
    {
        ESP_LOGE(TAG, "Failed to create LVGL display object");
        return ESP_ERR_NO_MEM;
    }  
    ESP_LOGD(TAG, "LVGL display object created successfully");

    lv_color_format_t color_format = elh_driver_color_format_to_lv(driver->color_format);
    lv_display_set_color_format(display, color_format);
    ESP_LOGD(TAG, "Color format set to %d", color_format);

    uint32_t buffer_size = ((uint32_t)driver->screen_width * driver->screen_height * lv_color_format_get_size(color_format)) / 10;
    ESP_LOGI(TAG, "Buffer size: %u bytes", buffer_size);

    if (driver->transport->bind != NULL)
    {
        ESP_LOGI(TAG, "Binding transport layer...");
        esp_err_t bind_result = driver->transport->bind(driver->transport, buffer_size);
        if (bind_result != ESP_OK)
        {
            ESP_LOGE(TAG, "Transport bind failed with error: %s", esp_err_to_name(bind_result));
            lv_display_delete(display);
            return bind_result;
        }
        ESP_LOGD(TAG, "Transport layer bound successfully");
    }

    ESP_LOGI(TAG, "Initializing driver...");
    esp_err_t initialize_result = driver->initialize(driver);
    if(initialize_result != ESP_OK)
    {
        ESP_LOGE(TAG, "Driver initialization failed with error: %s", esp_err_to_name(initialize_result));
        lv_display_delete(display);
        return initialize_result;
    }
    ESP_LOGD(TAG, "Driver initialized successfully");

    ESP_LOGI(TAG, "Allocating display buffer...");
    uint8_t *buffer = malloc(buffer_size);
    if (!buffer)
    {
        ESP_LOGE(TAG, "Failed to allocate display buffer of size %u bytes", buffer_size);
        lv_display_delete(display);
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGD(TAG, "Display buffer allocated at %p", buffer);

    lv_display_set_buffers(display, buffer, NULL, buffer_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, elh_display_flush_cb);
    ESP_LOGD(TAG, "Display callback functions set");
    
    // Store driver pointer as user data for use in flush callback
    lv_display_set_user_data(display, (void *)(uintptr_t)driver);
    lv_display_set_default(display);
    ESP_LOGD(TAG, "Display configured as default");

    *out_display = display;
    ESP_LOGI(TAG, "Display created and initialized successfully");
    return ESP_OK;
}
