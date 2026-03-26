#pragma once

#include "elh_transport.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include <stdbool.h>

typedef struct
{
    elh_transport_t base;
    spi_device_handle_t device_handle;
    gpio_num_t select_pin;
    gpio_num_t mode_pin;
    gpio_num_t miso_pin;
    gpio_num_t mosi_pin;
    gpio_num_t clock_pin;
    spi_host_device_t spi_host;
    int clock_speed_hz;
    size_t max_transfer_sz;
    bool is_initialized;
} elh_spi_transport_t;

typedef struct
{
    gpio_num_t miso_pin;
    gpio_num_t mosi_pin;
    gpio_num_t clock_pin;
    gpio_num_t select_pin;
    gpio_num_t mode_pin;
    spi_host_device_t spi_host;
    int clock_speed_hz;
} elh_spi_transport_config_t;

esp_err_t elh_spi_transport_create(const elh_spi_transport_config_t *config, elh_spi_transport_t *transport);

void elh_spi_transport_destroy(elh_transport_t *transport);