#include "transports/elh_spi_transport.h"
#include "elh_driver_internal.h"
#include "drivers/elh_st7735_common.h"
#include "drivers/elh_st7735_green.h"
#include "esp_err.h"
#include "utils/flow.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

#define U16_U8_HI(i) ((uint8_t)((uint16_t)i >> 8))
#define U16_U8_LO(i) ((uint8_t)i)

typedef struct
{
    uint8_t madctl;
    uint8_t caset[4];
    uint8_t raset[4];
} __attribute__((packed)) init_params_t;

#define PARAM_MADCTL_INDEX offsetof(init_params_t, madctl)
#define PARAM_MADCTL_SIZE  sizeof(((init_params_t *)0)->madctl)
#define PARAM_CASET_INDEX  offsetof(init_params_t, caset)
#define PARAM_CASET_SIZE   sizeof(((init_params_t *)0)->caset)
#define PARAM_RASET_INDEX  offsetof(init_params_t, raset)
#define PARAM_RASET_SIZE   sizeof(((init_params_t *)0)->raset)

static const uint8_t init_script[] = {
    COMMAND(ST7735_SWRESET), // Software reset
    DELAY(150),
    COMMAND(ST7735_SLPOUT), // Out of sleep mode
    DELAY(500),
    COMMAND(ST7735_FRMCTR1, 0x01, 0x2C, 0x2D),                    // Frame rate control - normal mode: [Rate = fosc/(1x2+40) * (LINE+2C+2D)]
    COMMAND(ST7735_FRMCTR2, 0x01, 0x2C, 0x2D),                    // Frame rate control - idle mode: [Rate = fosc/(1x2+40) * (LINE+2C+2D)]
    COMMAND(ST7735_FRMCTR3, 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D),  // Frame rate control - partial mode: [3|Dot inversion mode, 3|Line inversion mode]
    COMMAND(ST7735_INVCTR, 0x07),                                 // Inversion control: [None]
    COMMAND(ST7735_PWCTR1, 0xA2, 0x02, 0x84),                     // Power control: [??, -4.6V, Auto Mode]
    COMMAND(ST7735_PWCTR2, 0xC5),                                 // Power control: [VGH25 = 2.4C VGSEL = -10 VGH = 3 * AVDD]
    COMMAND(ST7735_PWCTR3, 0x0A, 0x00),                           // Power control: [Opamp current small, Boost frequency]
    COMMAND(ST7735_PWCTR4, 0x8A, 0x2A),                           // Power control: [BCLK/2, Opamp current small & Medium low]
    COMMAND(ST7735_PWCTR5, 0x8A, 0xEE),                           // Power control: [??, ??]
    COMMAND(ST7735_VMCTR1, 0x0E),                                 // Power control: [??]
    COMMAND(ST7735_INVOFF),                                       // Don't invert display
    PARAMS(ST7735_MADCTL, PARAM_MADCTL_INDEX, PARAM_MADCTL_SIZE), // Get the MADCTL value from the parameters
    COMMAND(ST7735_COLMOD, 0x05),                                 // Color mode: [16-bit Color]
    PARAMS(ST7735_CASET, PARAM_CASET_INDEX, PARAM_CASET_SIZE),     // Column address set: full screen width (with offset)
    PARAMS(ST7735_RASET, PARAM_RASET_INDEX, PARAM_RASET_SIZE),     // Row address set: full screen height (with offset)
    COMMAND(ST7735_GMCTRP1, 0x02, 0x1c, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2d, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10),
    COMMAND(ST7735_GMCTRN1, 0x03, 0x1d, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10),
    COMMAND(ST7735_NORON),
    DELAY(10),
    COMMAND(ST7735_DISPON),
    DELAY(100),
    SCRIPT_END,
};

// --- Forward declarations ---
static esp_err_t initialize(const elh_driver_t *driver);
static esp_err_t reset(const elh_driver_t *driver);
static esp_err_t set_rotation(const elh_driver_t *driver, uint8_t rotation);
static esp_err_t set_window(const elh_driver_t *driver, uint16_t column_start, uint16_t row_start, uint16_t column_end, uint16_t row_end);
static esp_err_t write_pixels(const elh_driver_t *driver, const void *pixel_data, size_t data_length_bytes);
static esp_err_t map_color_order(elh_color_order_t generic_order, elh_st7735_color_order_t *st7735_order);
static esp_err_t map_rotation(elh_rotation_t generic_rotation, elh_st7735_rotation_t *st7735_rotation); 

// --- Public Methods ---
esp_err_t elh_st7735_green_create_driver(const elh_st7735_green_config_t *config, elh_transport_t *transport, elh_st7735_green_driver_t *driver)
{
    if (config == NULL || transport == NULL || driver == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(driver, 0, sizeof(elh_st7735_green_driver_t));

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << config->reset_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = true,
    };
    RETURN_IF_ERROR(gpio_config(&io_conf));

    driver->base.color_format = config->color_format;
    driver->base.color_order = config->color_order;
    driver->base.rotation = config->rotation;
    driver->base.initialize = initialize;
    driver->base.reset = reset;
    driver->base.set_rotation = set_rotation;
    driver->base.set_window = set_window;
    driver->base.write_pixels = write_pixels;
    driver->base.screen_width = config->width;
    driver->base.screen_height = config->height;
    driver->base.transport = transport;

    driver->reset_pin = config->reset_pin;
    driver->x_offset = config->x_offset;
    driver->y_offset = config->y_offset;

    return ESP_OK;
}

// --- Internal Methods ---
static esp_err_t initialize(const elh_driver_t *driver)
{
    if (driver == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    elh_st7735_color_order_t color_order;
    RETURN_IF_ERROR(map_color_order(driver->color_order, &color_order));

    elh_st7735_rotation_t rotation;
    RETURN_IF_ERROR(map_rotation(driver->rotation, &rotation));

    const elh_st7735_green_driver_t *st7735_driver = (const elh_st7735_green_driver_t *)driver;
    bool mv_active = driver->rotation == ELH_ROTATION_90 || driver->rotation == ELH_ROTATION_270;
    uint16_t col_offset = mv_active ? st7735_driver->y_offset : st7735_driver->x_offset;
    uint16_t row_offset = mv_active ? st7735_driver->x_offset : st7735_driver->y_offset;
    uint16_t col_end = col_offset + (mv_active ? driver->screen_height : driver->screen_width) - 1;
    uint16_t row_end = row_offset + (mv_active ? driver->screen_width : driver->screen_height) - 1;

    init_params_t parameters = {
        .madctl = rotation | color_order,
        .caset  = { U16_U8_HI(col_offset), U16_U8_LO(col_offset), U16_U8_HI(col_end), U16_U8_LO(col_end) },
        .raset  = { U16_U8_HI(row_offset), U16_U8_LO(row_offset), U16_U8_HI(row_end), U16_U8_LO(row_end) },
    };

    RETURN_IF_ERROR(reset(driver));
    RETURN_IF_ERROR(elh_execute_command_script(driver, init_script, &parameters, sizeof(parameters)));

    return ESP_OK;
}

static esp_err_t reset(const elh_driver_t *base_driver)
{
    if (base_driver == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const elh_st7735_green_driver_t *driver = ((const elh_st7735_green_driver_t *)base_driver);

    RETURN_IF_ERROR(gpio_set_level(driver->reset_pin, 0));
    vTaskDelay(pdMS_TO_TICKS(20));

    RETURN_IF_ERROR(gpio_set_level(driver->reset_pin, 1));
    vTaskDelay(pdMS_TO_TICKS(150));

    return ESP_OK;
}

static esp_err_t set_window(const elh_driver_t *base_driver, uint16_t column_start, uint16_t row_start, uint16_t column_end, uint16_t row_end)
{
    const elh_st7735_green_driver_t *driver = (const elh_st7735_green_driver_t *)base_driver;

    // When the MV bit is set (90° and 270°), the ST7735 swaps column and row
    // address axes in memory, so the offsets must be swapped to match.
    bool mv_active = base_driver->rotation == ELH_ROTATION_90 || base_driver->rotation == ELH_ROTATION_270;
    uint16_t col_offset = mv_active ? driver->y_offset : driver->x_offset;
    uint16_t row_offset = mv_active ? driver->x_offset : driver->y_offset;

    column_start += col_offset;
    column_end   += col_offset;
    row_start    += row_offset;
    row_end      += row_offset;

    const elh_transport_t *transport = base_driver->transport;

    uint8_t caset[] = { U16_U8_HI(column_start), U16_U8_LO(column_start), U16_U8_HI(column_end), U16_U8_LO(column_end) };
    uint8_t raset[] = { U16_U8_HI(row_start),    U16_U8_LO(row_start),    U16_U8_HI(row_end),    U16_U8_LO(row_end)    };

    RETURN_IF_ERROR(transport->send_command(transport, ST7735_CASET));
    RETURN_IF_ERROR(transport->send_data(transport, caset, sizeof(caset)));
    RETURN_IF_ERROR(transport->send_command(transport, ST7735_RASET));
    RETURN_IF_ERROR(transport->send_data(transport, raset, sizeof(raset)));

    return ESP_OK;
}

 static esp_err_t write_pixels(const elh_driver_t *driver, const void *pixel_data, size_t data_length_bytes)
{
    RETURN_IF_ERROR(driver->transport->send_command(driver->transport, ST7735_RAMWR));
    return driver->transport->send_data(driver->transport, pixel_data, data_length_bytes);
}

static esp_err_t set_rotation(const elh_driver_t *driver, uint8_t rotation)
{
    if (driver == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    elh_st7735_color_order_t color_order;
    RETURN_IF_ERROR(map_color_order(driver->color_order, &color_order));

    elh_st7735_rotation_t st7735_rotation;
    RETURN_IF_ERROR(map_rotation((elh_rotation_t)rotation, &st7735_rotation));

    uint8_t madctl = (uint8_t)st7735_rotation | (uint8_t)color_order;
    RETURN_IF_ERROR(driver->transport->send_command(driver->transport, ST7735_MADCTL));
    RETURN_IF_ERROR(driver->transport->send_data(driver->transport, &madctl, 1));

    return ESP_OK;
}

static esp_err_t map_color_order(elh_color_order_t generic_order, elh_st7735_color_order_t *st7735_order)
{
    if (st7735_order == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    switch (generic_order)
    {
    case SCREEN_COLOR_ORDER_RGB:
        *st7735_order = ELH_ST7735_RGB;
        break;
    case SCREEN_COLOR_ORDER_BGR:
        *st7735_order = ELH_ST7735_BGR;
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_OK;
}

static esp_err_t map_rotation(elh_rotation_t generic_rotation, elh_st7735_rotation_t *st7735_rotation)
{
    if (st7735_rotation == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    switch (generic_rotation)
    {
    case ELH_ROTATION_0:
        *st7735_rotation = ELH_ST7735_ROTATION_0;
        break;
    case ELH_ROTATION_90:
        *st7735_rotation = ELH_ST7735_ROTATION_90;
        break;
    case ELH_ROTATION_180:
        *st7735_rotation = ELH_ST7735_ROTATION_180;
        break;
    case ELH_ROTATION_270:
        *st7735_rotation = ELH_ST7735_ROTATION_270;
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_OK;
}