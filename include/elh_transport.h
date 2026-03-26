#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef struct elh_transport_t
{
    esp_err_t (*send_command)(const struct elh_transport_t *transport, uint8_t command);
    esp_err_t (*send_data)(const struct elh_transport_t *transport, const void *data, size_t data_length);
    esp_err_t (*bind)(struct elh_transport_t *transport, size_t max_transfer_sz);
} elh_transport_t;
