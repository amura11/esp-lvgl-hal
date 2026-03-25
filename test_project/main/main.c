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
#include "lvgl.h"

#include "transports/elh_spi_transport.h"
#include "drivers/elh_st7735_green.h"
#include "elh_lvgl.h"

static const char *TAG = "test_app";

// --- Pin definitions (adjust to your wiring) ---
#define PIN_MISO    GPIO_NUM_NC
#define PIN_MOSI    GPIO_NUM_22
#define PIN_CLOCK   GPIO_NUM_23
#define PIN_CS      GPIO_NUM_21
#define PIN_DC      GPIO_NUM_1
#define PIN_RESET   GPIO_NUM_3

// --- Screen dimensions (128x160 typical ST7735) ---
#define SCREEN_W    128
#define SCREEN_H    160

static void build_ui(void)
{
    lv_obj_t *screen = lv_screen_active();

    // Background color
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    // Title label
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "ESP LVGL HAL");
    lv_obj_set_style_text_color(title, lv_color_hex(0xe94560), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // A simple filled rectangle as a color swatch
    lv_obj_t *rect = lv_obj_create(screen);
    lv_obj_set_size(rect, 80, 40);
    lv_obj_align(rect, LV_ALIGN_CENTER, 0, -10);
    lv_obj_set_style_bg_color(rect, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_color(rect, lv_color_hex(0xe94560), LV_PART_MAIN);
    lv_obj_set_style_border_width(rect, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(rect, 8, LV_PART_MAIN);

    lv_obj_t *rect_label = lv_label_create(rect);
    lv_label_set_text(rect_label, "Hello!");
    lv_obj_set_style_text_color(rect_label, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(rect_label, LV_ALIGN_CENTER, 0, 0);

    // Status label at bottom
    lv_obj_t *status = lv_label_create(screen);
    lv_label_set_text(status, "Running...");
    lv_obj_set_style_text_color(status, lv_color_hex(0x888888), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(status, LV_ALIGN_BOTTOM_MID, 0, -8);
}

void app_main(void)
{
    esp_err_t ret;

    // 1. Create SPI transport
    elh_spi_transport_t spi_transport;
    elh_spi_transport_config_t spi_config = {
        .miso_pin      = PIN_MISO,
        .mosi_pin      = PIN_MOSI,
        .clock_pin     = PIN_CLOCK,
        .select_pin    = PIN_CS,
        .mode_pin      = PIN_DC,
        .reset_pin     = PIN_RESET,
        .spi_host      = SPI2_HOST,
        .clock_speed_hz = 26 * 1000 * 1000,
    };

    ret = elh_spi_transport_create(&spi_config, &spi_transport);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI transport create failed: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "SPI transport created");

    // 2. Create ST7735 driver
    elh_st7735_green_driver_t st7735_driver;
    elh_st7735_green_config_t driver_config = {
        .width        = SCREEN_W,
        .height       = SCREEN_H,
        .x_offset     = 0,
        .y_offset     = 0,
        .reset_pin    = PIN_RESET,
        .color_order  = SCREEN_COLOR_ORDER_BGR,
        .color_format = SCREEN_COLOR_FORMAT_RGB565,
        .rotation     = ELH_ROTATION_0,
        .variant      = DEFAULT,
    };

    ret = elh_st7735_green_create_driver(&driver_config, &spi_transport.base, &st7735_driver);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Driver create failed: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "ST7735 driver created");

    // 3. Initialize the display hardware
    ret = st7735_driver.base.initialize(&st7735_driver.base);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Display initialize failed: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "Display initialized");

    // 4. Initialize LVGL
    lv_init();
    ESP_LOGI(TAG, "LVGL initialized");

    // 5. Create LVGL display backed by our driver
    lv_display_t *display = NULL;
    ret = elh_create_display(&st7735_driver.base, &display);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "elh_create_display failed: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "LVGL display created (%dx%d)", SCREEN_W, SCREEN_H);

    // 6. Build the example UI
    build_ui();

    // 7. Main loop — drive LVGL tick and task handler
    ESP_LOGI(TAG, "Entering main loop");
    while (1) {
        lv_tick_inc(10);
        lv_task_handler();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
