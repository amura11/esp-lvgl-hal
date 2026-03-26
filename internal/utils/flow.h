#ifndef ESP_LVGL_HAL_FLOW_H
#define ESP_LVGL_HAL_FLOW_H

#include <stdint.h>
#include "esp_err.h"

#define FLOW_SECTION_IF_INTERNAL_(test, x) for (uint8_t x = 0; x == 0 && (test); x++)
#define FLOW_SECTION_START_INTERNAL_(x) for (uint8_t x = 0; x == 0; x++)

/// @brief Starts a section if the provided test is true, otherwise it will be skipped.
/// @note Use LEAVE_IF inside the section to exit early.
/// @param test The statement to check before entering the section.
#define SECTION_START_IF(test) FLOW_SECTION_IF_INTERNAL_(test, FLOW_x_##__COUNTER__)

/// @brief Starts an unconditional section. Use LEAVE_IF inside to exit early.
#define SECTION_START() FLOW_SECTION_START_INTERNAL_(FLOW_x_##__COUNTER__)

/// @brief Leaves the current section if the test is true.
/// @note Must be used inside a SECTION_START or SECTION_START_IF block.
/// @param test The statement to check before leaving the section.
#define LEAVE_IF(test) \
    if (test)          \
    {                  \
        break;         \
    }

/// @brief Returns the provided value if the test is true.
/// @param test The statement to check before returning the provided value.
/// @param value The value to return when the statement is true.
#define RETURN_IF(test, value) \
    if (test)                  \
    {                          \
        return value;          \
    }

/// @brief Calls an esp_err_t-returning expression and returns its value if it is not ESP_OK.
/// @param call The expression to evaluate.
#define RETURN_IF_ERROR(call)                  \
    do                                         \
    {                                          \
        esp_err_t flow_result_ = (call);       \
        if (flow_result_ != ESP_OK)            \
        {                                      \
            return flow_result_;               \
        }                                      \
    } while (0)

#endif // ESP_LVGL_HAL_FLOW_H
