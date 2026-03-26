#include "transports/elh_spi_transport.h"
#include "utils/flow.h"
#include <string.h>

typedef enum
{
    MODE_COMMAND = 0,
    MODE_DATA = 1
} elh_spi_dc_mode_t;

typedef struct
{
    elh_spi_dc_mode_t mode_value;
    gpio_num_t mode_pin;
} transaction_user_data_t;

// --- Forward declarations ---
static void pre_transfer_callback(spi_transaction_t *transaction);
static esp_err_t bind(elh_transport_t *transport, size_t max_transfer_sz);
static esp_err_t send_command(const elh_transport_t *transport, uint8_t command);
static esp_err_t send_data(const elh_transport_t *transport, const void *data, size_t data_length);

// --- Public Methods ---
esp_err_t elh_spi_transport_create(const elh_spi_transport_config_t *config, elh_spi_transport_t *transport)
{
    if (config == NULL || transport == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(transport, 0, sizeof(elh_spi_transport_t));

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << config->mode_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = true,
    };

    RETURN_IF_ERROR(gpio_config(&io_conf));

    transport->base.send_command = send_command;
    transport->base.send_data = send_data;
    transport->base.bind = bind;
    transport->mode_pin = config->mode_pin;
    transport->select_pin = config->select_pin;
    transport->miso_pin = config->miso_pin;
    transport->mosi_pin = config->mosi_pin;
    transport->clock_pin = config->clock_pin;
    transport->spi_host = config->spi_host;
    transport->clock_speed_hz = config->clock_speed_hz;
    transport->is_initialized = false;

    return ESP_OK;
}

// --- Internal Methods ---
static esp_err_t bind(elh_transport_t *base_transport, size_t max_transfer_sz)
{
    elh_spi_transport_t *transport = (elh_spi_transport_t *)base_transport;

    if (transport->is_initialized)
    {
        return ESP_OK;
    }

    spi_bus_config_t bus_config = {
        .miso_io_num = transport->miso_pin,
        .mosi_io_num = transport->mosi_pin,
        .sclk_io_num = transport->clock_pin,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = max_transfer_sz,
    };

    spi_device_interface_config_t device_config = {
        .clock_speed_hz = transport->clock_speed_hz,
        .mode = 0,
        .spics_io_num = transport->select_pin,
        .queue_size = 1,
        .pre_cb = pre_transfer_callback,
    };

    RETURN_IF_ERROR(spi_bus_initialize(transport->spi_host, &bus_config, SPI_DMA_CH_AUTO));

    spi_device_handle_t device_handle;
    RETURN_IF_ERROR(spi_bus_add_device(transport->spi_host, &device_config, &device_handle));

    transport->device_handle = device_handle;
    transport->max_transfer_sz = max_transfer_sz;
    transport->is_initialized = true;

    return ESP_OK;
}

static void pre_transfer_callback(spi_transaction_t *transaction)
{
    transaction_user_data_t *data = (transaction_user_data_t *)transaction->user;
    if (data != NULL)
    {
        gpio_set_level(data->mode_pin, data->mode_value);
    }
}

static esp_err_t send_command(const elh_transport_t *transport, uint8_t command)
{
    elh_spi_transport_t *spi_transport = (elh_spi_transport_t *)transport;

    if (!spi_transport->is_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    transaction_user_data_t user_data = {
        .mode_pin = spi_transport->mode_pin,
        .mode_value = MODE_COMMAND,
    };

    spi_transaction_t transaction = {0};
    transaction.user = (void *)&user_data;
    transaction.flags = SPI_TRANS_USE_TXDATA;
    transaction.length = 8;
    transaction.tx_data[0] = command;

    return spi_device_polling_transmit(spi_transport->device_handle, &transaction);
}

static esp_err_t send_data(const elh_transport_t *transport, const void *data, size_t data_length)
{
    elh_spi_transport_t *spi_transport = (elh_spi_transport_t *)transport;

    if (!spi_transport->is_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    transaction_user_data_t user_data = {
        .mode_pin = spi_transport->mode_pin,
        .mode_value = MODE_DATA,
    };

    size_t offset = 0;
    while (offset < data_length)
    {
        size_t chunk_size = data_length - offset;
        if (chunk_size > (size_t)spi_transport->max_transfer_sz)
        {
            chunk_size = spi_transport->max_transfer_sz;
        }

        spi_transaction_t transaction = {0};
        transaction.user = (void *)&user_data;
        transaction.length = 8 * chunk_size;
        transaction.tx_buffer = (const uint8_t *)data + offset;

        RETURN_IF_ERROR(spi_device_polling_transmit(spi_transport->device_handle, &transaction));

        offset += chunk_size;
    }

    return ESP_OK;
}