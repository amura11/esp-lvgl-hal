#pragma once

#include "transport.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"

typedef struct
{
    eld_transport_t *base;
    spi_device_handle_t device_handle;
    gpio_num_t select_pin;
    gpio_num_t mode_pin;
} eld_spi_transport_t;

typedef struct
{
    gpio_num_t miso_pin;
    gpio_num_t mosi_pin;
    gpio_num_t clock_pin;
    gpio_num_t select_pin;
    gpio_num_t mode_pin;
    gpio_num_t reset_pin;
    spi_host_device_t spi_host;
} eld_spi_transport_config_t;

esp_err_t eld_spi_transport_create(const eld_spi_transport_config_t *config, eld_spi_transport_t *transport);

void eld_spi_transport_destroy(eld_transport_t *transport);