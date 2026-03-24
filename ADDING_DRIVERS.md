# Adding a New Driver

This guide covers everything you need to write a new display driver for esp-lvgl-hal — the script macro system, the parameters mechanism, how to wire a driver struct together, and the design philosophy behind variant handling.

---

## Design Philosophy: One Driver Per Variant

Display controllers often come in multiple hardware variants that require different initialisation sequences. Rather than writing one driver full of `if (variant == X)` branches and interleaved chunks, **each variant gets its own driver**.

The trade-off is deliberate: yes, there is some repeated code between variants. That is fine. The goal is that any given driver file is easy to read start to finish without having to track conditional state in your head. When a variant behaves differently, you should be able to see exactly how without untangling logic.

So if you are adding an ST7789 and discover that the "v2" module needs a different gamma table and an extra init command — write `elh_st7789_v1.c` and `elh_st7789_v2.c`. Share a common header for register definitions. Do not bolt an `if (v2)` block into a single file.

---

## The Script System

Most display controllers are initialised by firing a fixed sequence of SPI commands followed by data bytes, with delays scattered throughout. The script system lets you express that sequence as a flat `static const uint8_t[]` array using macros, then execute it with `elh_execute_command_script()`.

Include `elh_driver_internal.h` (from the `internal/` directory) to get access to all of this.

### The Three Macro Types

#### `COMMAND(cmd, [data bytes...])`

Sends a command byte optionally followed by up to 32 inline data bytes.

```c
COMMAND(MY_REG_RESET)                         // command only, no data
COMMAND(MY_REG_COLMOD, 0x05)                  // command + 1 data byte
COMMAND(MY_REG_FRMCTR, 0x01, 0x2C, 0x2D)     // command + 3 data bytes
```

Under the hood this expands to a header byte encoding the data count, then the command byte, then the data. The header byte has the top two bits clear, which is how the executor identifies it as a plain command.

#### `DELAY(ms)`

Inserts a `vTaskDelay` into the sequence. The value is in milliseconds, up to 4095.

```c
DELAY(150)    // wait 150 ms
DELAY(500)    // wait 500 ms
```

The header byte for a delay has bit 7 set. The delay value is split across the low nibble of the header byte (high 4 bits of the value) and the following byte (low 8 bits).

#### `PARAMS(cmd, index, size)`

Sends a command byte followed by data pulled from a **parameters buffer** at runtime. Use this when data values are not known at compile time — for example, MADCTL (memory access / rotation bits) and CASET/RASET (column/row address ranges that depend on screen dimensions and offsets).

```c
PARAMS(MY_REG_MADCTL, PARAM_MADCTL_INDEX, PARAM_MADCTL_SIZE)
PARAMS(MY_REG_CASET,  PARAM_CASET_INDEX,  PARAM_CASET_SIZE)
```

The `index` is a byte offset into the parameters buffer. The `size` is how many bytes to send. Using `offsetof()` and `sizeof()` on a packed struct (see below) is the cleanest way to manage these.

#### `SCRIPT_END`

Every script must end with `SCRIPT_END`. The executor uses this as its termination sentinel.

```c
SCRIPT_END,
```

### Putting a Script Together

```c
static const uint8_t init_script[] = {
    COMMAND(MY_REG_SWRESET),
    DELAY(150),
    COMMAND(MY_REG_SLPOUT),
    DELAY(500),
    COMMAND(MY_REG_COLMOD, 0x05),
    PARAMS(MY_REG_MADCTL, PARAM_MADCTL_INDEX, PARAM_MADCTL_SIZE),
    PARAMS(MY_REG_CASET,  PARAM_CASET_INDEX,  PARAM_CASET_SIZE),
    COMMAND(MY_REG_DISPON),
    DELAY(100),
    SCRIPT_END,
};
```

---

## The Parameters Buffer

When values are only known at runtime (rotation, screen dimensions, offsets) you pass them separately as a flat byte buffer alongside the script. The `PARAMS` macro references positions within that buffer by byte offset and size.

The cleanest pattern is a packed struct:

```c
typedef struct
{
    uint8_t  madctl;
    uint8_t  colmod;
    uint8_t  caset[4];
    uint8_t  raset[4];
} __attribute__((packed)) init_params_t;

#define PARAM_MADCTL_INDEX  offsetof(init_params_t, madctl)
#define PARAM_MADCTL_SIZE   sizeof(((init_params_t *)0)->madctl)
#define PARAM_COLMOD_INDEX  offsetof(init_params_t, colmod)
#define PARAM_COLMOD_SIZE   sizeof(((init_params_t *)0)->colmod)
#define PARAM_CASET_INDEX   offsetof(init_params_t, caset)
#define PARAM_CASET_SIZE    sizeof(((init_params_t *)0)->caset)
#define PARAM_RASET_INDEX   offsetof(init_params_t, raset)
#define PARAM_RASET_SIZE    sizeof(((init_params_t *)0)->raset)
```

Then in `initialize()`, fill the struct and pass it:

```c
init_params_t params = {
    .madctl = rotation | color_order,
    .caset  = { HI(col_start), LO(col_start), HI(col_end), LO(col_end) },
    .raset  = { HI(row_start), LO(row_start), HI(row_end), LO(row_end) },
};

elh_execute_command_script(driver, init_script, &params, sizeof(params));
```

The `__attribute__((packed))` is important — without it, the compiler may insert padding bytes that would throw off your `offsetof()` values.

---

## Wiring Up a Driver Struct

A driver is a `elh_driver_t` with function pointers filled in, embedded inside a larger driver-specific struct that carries any extra state (GPIO pins, offsets, etc.).

### 1. Define your structs in the public header

```c
// include/drivers/elh_mydriver.h

#include "elh_driver.h"

typedef struct
{
    uint16_t width;
    uint16_t height;
    uint16_t x_offset;
    uint16_t y_offset;
    gpio_num_t reset_pin;
    elh_color_order_t color_order;
    elh_color_format_t color_format;
    elh_rotation_t rotation;
} elh_mydriver_config_t;

typedef struct
{
    elh_driver_t base;        // must be first — base is cast to elh_driver_t* throughout
    gpio_num_t reset_pin;
    uint16_t x_offset;
    uint16_t y_offset;
} elh_mydriver_driver_t;

esp_err_t elh_mydriver_create_driver(
    const elh_mydriver_config_t *config,
    const elh_transport_t *transport,
    elh_mydriver_driver_t *driver
);
```

`base` must be the first field so that a pointer to `elh_mydriver_driver_t` can be safely cast to `elh_driver_t *` and back again.

### 2. Implement the required callbacks

Every driver must implement these five functions and assign them to the base struct:

| Callback | Signature | Responsibility |
|---|---|---|
| `initialize` | `esp_err_t (*)(const elh_driver_t *)` | Hardware reset + init script |
| `reset` | `esp_err_t (*)(const elh_driver_t *)` | Toggle the reset pin |
| `set_rotation` | `esp_err_t (*)(const elh_driver_t *, uint8_t)` | Update MADCTL register |
| `set_window` | `esp_err_t (*)(const elh_driver_t *, u16, u16, u16, u16)` | Set CASET/RASET |
| `write_pixels` | `esp_err_t (*)(const elh_driver_t *, const void *, size_t)` | Push pixel data |

Inside these functions, cast `elh_driver_t *` back to your concrete type to access the extra fields:

```c
static esp_err_t reset(const elh_driver_t *base_driver)
{
    const elh_mydriver_driver_t *driver = (const elh_mydriver_driver_t *)base_driver;

    gpio_set_level(driver->reset_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(driver->reset_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(150));

    return ESP_OK;
}
```

### 3. Implement the constructor

```c
esp_err_t elh_mydriver_create_driver(
    const elh_mydriver_config_t *config,
    const elh_transport_t *transport,
    elh_mydriver_driver_t *driver)
{
    if (config == NULL || transport == NULL || driver == NULL)
        return ESP_ERR_INVALID_ARG;

    memset(driver, 0, sizeof(elh_mydriver_driver_t));

    driver->base.initialize   = initialize;
    driver->base.reset        = reset;
    driver->base.set_rotation = set_rotation;
    driver->base.set_window   = set_window;
    driver->base.write_pixels = write_pixels;
    driver->base.transport    = transport;
    driver->base.screen_width  = config->width;
    driver->base.screen_height = config->height;
    driver->base.color_order   = config->color_order;
    driver->base.color_format  = config->color_format;
    driver->base.rotation      = config->rotation;

    driver->reset_pin = config->reset_pin;
    driver->x_offset  = config->x_offset;
    driver->y_offset  = config->y_offset;

    return ESP_OK;
}
```

### 4. Implement `set_window`

This is called by LVGL before every flush. It needs to send CASET and RASET with the correct address window, adjusted by the display's memory offset. If your display has a memory offset (common with smaller panels that share a controller with larger ones), add it here:

```c
static esp_err_t set_window(const elh_driver_t *base_driver,
                             uint16_t col_start, uint16_t row_start,
                             uint16_t col_end,   uint16_t row_end)
{
    const elh_mydriver_driver_t *driver = (const elh_mydriver_driver_t *)base_driver;
    const elh_transport_t *t = base_driver->transport;

    // Swap offsets for 90°/270° because the controller's MV bit swaps its axes
    bool mv = base_driver->rotation == ELH_ROTATION_90
           || base_driver->rotation == ELH_ROTATION_270;
    col_start += mv ? driver->y_offset : driver->x_offset;
    col_end   += mv ? driver->y_offset : driver->x_offset;
    row_start += mv ? driver->x_offset : driver->y_offset;
    row_end   += mv ? driver->x_offset : driver->y_offset;

    uint8_t caset[] = { HI(col_start), LO(col_start), HI(col_end), LO(col_end) };
    uint8_t raset[] = { HI(row_start), LO(row_start), HI(row_end), LO(row_end) };

    RETURN_IF_ERROR(t->send_command(t, MY_REG_CASET));
    RETURN_IF_ERROR(t->send_data(t, caset, sizeof(caset)));
    RETURN_IF_ERROR(t->send_command(t, MY_REG_RASET));
    RETURN_IF_ERROR(t->send_data(t, raset, sizeof(raset)));

    return ESP_OK;
}
```

### 5. Implement `write_pixels`

Almost always a one-liner — just forward to the transport:

```c
static esp_err_t write_pixels(const elh_driver_t *driver,
                               const void *data, size_t len)
{
    return driver->transport->send_data(driver->transport, data, len);
}
```

---

## Helper Macros (flow.h)

`internal/utils/flow.h` provides a few macros worth using to keep error handling clean:

```c
// Return the error immediately if the call fails
RETURN_IF_ERROR(some_function());

// Return a specific value if the condition is true
RETURN_IF(ptr == NULL, ESP_ERR_INVALID_ARG);

// Conditional block — skipped entirely if test is false
SECTION_START_IF(some_condition) {
    // only runs if condition is true
    LEAVE_IF(something_went_wrong);
    do_work();
}
```

`RETURN_IF_ERROR` is the one you'll use most — wrap every transport call and ESP-IDF GPIO call with it.

---

## File Layout for a New Driver

```
components/esp-lvgl-hal/
├── include/drivers/
│   └── elh_mydriver.h          ← public: config struct, driver struct, create function
├── internal/drivers/
│   └── elh_mydriver_common.h   ← private: register defines, controller-specific enums
└── src/drivers/
    └── elh_mydriver.c          ← implementation
```

If you have multiple variants, keep `elh_mydriver_common.h` as the shared register file and create separate `.c` files per variant:

```
src/drivers/
    elh_mydriver_v1.c
    elh_mydriver_v2.c
```

Each gets its own `init_script[]` and whatever differences apply. The common header handles the shared register definitions so you don't duplicate those.

---

## Checklist

- [ ] Public header in `include/drivers/` with config struct, driver struct (base first), and `create_driver` declaration
- [ ] Register definitions in `internal/drivers/` if needed
- [ ] Packed `init_params_t` struct with `offsetof`/`sizeof` macros for runtime values
- [ ] `init_script[]` using `COMMAND`, `DELAY`, `PARAMS`, terminated with `SCRIPT_END`
- [ ] All five callbacks implemented: `initialize`, `reset`, `set_rotation`, `set_window`, `write_pixels`
- [ ] Constructor zeros the struct with `memset`, fills all function pointers
- [ ] `set_window` applies memory offsets and handles the MV (row/column swap) case for 90°/270° rotations
- [ ] If multiple variants exist, each is its own `.c` file — no variant branching inside a single driver
