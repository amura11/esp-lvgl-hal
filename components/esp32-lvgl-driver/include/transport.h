#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef struct eld_transport_t
{
    esp_err_t (*send_command_script)(const eld_transport_t *transport, const uint8_t *script, const uint8_t *parameters, size_t parameters_length);
    esp_err_t (*send_command)(const eld_transport_t *transport, uint8_t command);
    esp_err_t (*send_data)(const eld_transport_t *transport, const void *data, size_t data_length);
} eld_transport_t;
