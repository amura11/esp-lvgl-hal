/*
 * SPDX-License-Identifier: CC0-1.0
 *
 * Test application for esp32-lvgl-driver component
 */

#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp32_lvgl_driver.h"

static const char *TAG = "test_app";

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32 LVGL Driver Test Application");
    
    // Initialize the LVGL driver component
    int ret = esp32_lvgl_driver_init();
    if (ret != 0) {
        ESP_LOGE(TAG, "Failed to initialize LVGL driver");
        return;
    }
    
    ESP_LOGI(TAG, "LVGL driver initialized successfully");
    
    // Add your test code here
    vTaskDelay(pdMS_TO_TICKS(1000));
    ESP_LOGI(TAG, "Test application running");
}
