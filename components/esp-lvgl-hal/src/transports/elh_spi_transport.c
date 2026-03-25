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
static void post_transfer_callback(spi_transaction_t *transaction);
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

    spi_bus_config_t bus_config = {
        .miso_io_num = config->miso_pin,
        .mosi_io_num = config->mosi_pin,
        .sclk_io_num = config->clock_pin,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    spi_device_interface_config_t device_config = {
        .clock_speed_hz = config->clock_speed_hz,
        .mode = 0,
        .spics_io_num = config->select_pin,
        .queue_size = 7,
        .pre_cb = pre_transfer_callback,
        .post_cb = post_transfer_callback,
    };

    gpio_config_t io_conf = {
        .pin_bit_mask = ((1ULL << config->reset_pin) | (1ULL << config->mode_pin)),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = true,
    };

    // Setup the non-SPI GPIOs
    RETURN_IF_ERROR(gpio_config(&io_conf));

    // Setup the SPI bus
    RETURN_IF_ERROR(spi_bus_initialize(config->spi_host, &bus_config, SPI_DMA_CH_AUTO));

    // Configure the bus to have the device
    spi_device_handle_t device_handle;
    RETURN_IF_ERROR(spi_bus_add_device(config->spi_host, &device_config, &device_handle));

    // Configure the transport struct
    transport->base.send_command = send_command;
    transport->base.send_data = send_data;
    transport->device_handle = device_handle;
    transport->mode_pin = config->mode_pin;
    transport->select_pin = config->select_pin;

    return ESP_OK;
}

// --- Internal Methods ---
static void pre_transfer_callback(spi_transaction_t *transaction)
{
    transaction_user_data_t *data = (transaction_user_data_t *)transaction->user;
    if (data != NULL)
    {
        gpio_set_level(data->mode_pin, data->mode_value);
    }
}

static void post_transfer_callback(spi_transaction_t *transaction)
{
    transaction_user_data_t *data = (transaction_user_data_t *)transaction->user;
    if (data != NULL)
    {
        free(data);
        transaction->user = NULL;
    }
}

static esp_err_t send_command(const elh_transport_t *transport, uint8_t command)
{
    elh_spi_transport_t *spi_transport = (elh_spi_transport_t *)transport;

    transaction_user_data_t *user_data = malloc(sizeof(transaction_user_data_t));
    if (user_data == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    user_data->mode_pin = spi_transport->mode_pin;
    user_data->mode_value = MODE_COMMAND;

    spi_transaction_t transaction = {0};
    transaction.user = (void *)user_data;
    transaction.length = 8;
    transaction.tx_buffer = &command;

    esp_err_t result = spi_device_polling_transmit(spi_transport->device_handle, &transaction);
    
    // If transmission failed, free the user_data since post_cb won't be called
    if (result != ESP_OK)
    {
        free(user_data);
    }
    
    return result;
}

static esp_err_t send_data(const elh_transport_t *transport, const void *data, size_t data_length)
{
    elh_spi_transport_t *spi_transport = (elh_spi_transport_t *)transport;

    transaction_user_data_t *user_data = malloc(sizeof(transaction_user_data_t));
    if (user_data == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    user_data->mode_pin = spi_transport->mode_pin;
    user_data->mode_value = MODE_DATA;

    spi_transaction_t transaction = {0};
    transaction.user = (void *)user_data;
    transaction.length = 8 * data_length;
    transaction.tx_buffer = data;

    esp_err_t result = spi_device_polling_transmit(spi_transport->device_handle, &transaction);
    
    // If transmission failed, free the user_data since post_cb won't be called
    if (result != ESP_OK)
    {
        free(user_data);
    }
    
    return result;
}