#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "elh_driver_internal.h"

#define IS_DELAY(x) ((x & DELAY_FLAG) == DELAY_FLAG)
#define IS_COMMAND(x) ((x & 0b11000000) == 0)
#define IS_PARAMETERS(x) ((x & PARAMETERS_FLAG) == PARAMETERS_FLAG)

#define GET_DATA_LENGTH(x) (x & 0b00111111)
#define GET_DELAY_VALUE(b1, b2) (uint16_t)(((((uint32_t)b1) & 0x0F) << 8) | (((uint32_t)b2) & 0xFF))
#define GET_PARAM_INDEX(header, index_low) (uint16_t)((((uint32_t)((header) & 0x3F)) << 8) | (((uint32_t)(index_low)) & 0xFF))

esp_err_t elh_execute_command_script(const elh_driver_t *driver, const uint8_t *script, const void *parameters, size_t parameters_length)
{
    const uint8_t *param_bytes = (const uint8_t *)parameters;
    esp_err_t result = ESP_OK;
    size_t script_index = 0;
    uint8_t header;
    uint8_t command;
    uint8_t data_length;
    uint16_t delay;

    while (result == ESP_OK)
    {
        header = script[script_index++];

        if (header == SCRIPT_END)
        {
            break;
        }

        command = script[script_index++]; // Index will always be at the data or the start of the next block

        if (IS_COMMAND(header))
        {
            // ESP_LOGD(TAG, "Command #%d at index %d is 0x%X with header 0x%X", length, index, command, header);
            // ESP_LOGD(TAG, "Sending command 0x%x", command);

            data_length = GET_DATA_LENGTH(header);

            // Send command
            result = driver->transport->send_command(driver->transport, command);

            // Send data
            if (data_length > 0 && result == ESP_OK)
            {
                // ESP_LOGD(TAG, "Sending data of length %d", data_length);

                result = driver->transport->send_data(driver->transport, &script[script_index], data_length);

                script_index += data_length;
            }
        }
        else if (IS_PARAMETERS(header))
        {
            uint8_t param_index_low;
            uint8_t param_size;
            uint16_t param_index;

            param_index_low = script[script_index++];
            param_size = script[script_index++];
            param_index = GET_PARAM_INDEX(header, param_index_low);

            // ESP_LOGD(TAG, "PARAMS: command=0x%X, index=%d, size=%d", command, param_index, param_size);

            // Send command
            result = driver->transport->send_command(driver->transport, command);

            // Send data
            if (param_size > 0 && result == ESP_OK)
            {
                // ESP_LOGD(TAG, "Sending data from params[%d], length %d", param_index, param_size);

                result = driver->transport->send_data(driver->transport, &param_bytes[param_index], param_size);
            }
        }
        else if (IS_DELAY(header))
        {
            delay = GET_DELAY_VALUE(header, command);

            // ESP_LOGD(TAG, "Delaying for %d", delay);

            vTaskDelay(pdMS_TO_TICKS(delay));
        }
    }

    return result;
}