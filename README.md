# esp-lvgl-hal

An ESP-IDF component that wires [LVGL](https://lvgl.io/) to display hardware through a clean layered abstraction. You configure a transport (SPI), attach a driver (ST7735), hand it to LVGL, and get on with building your UI.

## Architecture

```
Your UI code (LVGL widgets)
        │
  elh_create_display()       ← elh_lvgl.h
        │
  elh_driver_t               ← elh_driver.h   (display controller abstraction)
        │
  elh_st7735_green           ← drivers/elh_st7735_green.h
        │
  elh_transport_t            ← elh_transport.h (bus abstraction)
        │
  elh_spi_transport          ← transports/elh_spi_transport.h
        │
     Hardware
```

Each layer is a thin struct with function pointers — no globals, no hidden state.

## Supported Hardware

| Driver | Variants |
|--------|----------|
| ST7735 (green tab) | Default, pixel fix, 128×128, 128×80 |

| Transport | Notes |
|-----------|-------|
| SPI | Full-duplex, configurable speed & host |

## Quick Start

### 1. Add the component

Copy `components/esp-lvgl-hal` into your project's `components/` directory, or add it as a managed component dependency.

### 2. Wire it up

```c
#include "transports/elh_spi_transport.h"
#include "drivers/elh_st7735_green.h"
#include "elh_lvgl.h"

// Transport
elh_spi_transport_t transport;
elh_spi_transport_create(&(elh_spi_transport_config_t){
    .mosi_pin      = GPIO_NUM_23,
    .clock_pin     = GPIO_NUM_18,
    .select_pin    = GPIO_NUM_5,
    .mode_pin      = GPIO_NUM_2,   // DC pin
    .reset_pin     = GPIO_NUM_4,
    .spi_host      = SPI2_HOST,
    .clock_speed_hz = 26 * 1000 * 1000,
}, &transport);

// Driver
elh_st7735_green_driver_t driver;
elh_st7735_green_create_driver(&(elh_st7735_green_config_t){
    .width        = 128,
    .height       = 160,
    .color_order  = SCREEN_COLOR_ORDER_BGR,
    .color_format = SCREEN_COLOR_FORMAT_RGB565,
    .rotation     = ELH_ROTATION_0,
    .variant      = DEFAULT,
}, &transport.base, &driver);

driver.base.initialize(&driver.base);

// LVGL
lv_init();
lv_display_t *display;
elh_create_display(&driver.base, &display);

// Your UI here — then drive LVGL in a loop:
while (1) {
    lv_tick_inc(10);
    lv_task_handler();
    vTaskDelay(pdMS_TO_TICKS(10));
}
```

### 3. Build

```bash
cd test_project
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

## ST7735 Variants

If your display looks wrong, try a different variant:

| Variant | When to use |
|---------|-------------|
| `DEFAULT` | Start here |
| `PIXEL_FIX` | Random pixels on screen edges |
| `PIXEL_FIX_128` | Random pixels on a 128×128 screen |
| `ROTATION_FIX_128` | Only part of 128×128 shown in rotation 0 & 1 |
| `ROTATION_FIX_160` | Only part of 128×80 shown in rotation 0 & 1 |

## Requirements

- ESP-IDF ≥ 5.0
- LVGL ^9.x

## Project Structure

```
esp-lvgl-hal/
├── components/esp-lvgl-hal/
│   ├── include/
│   │   ├── elh_driver.h
│   │   ├── elh_transport.h
│   │   ├── elh_lvgl.h
│   │   ├── drivers/elh_st7735_green.h
│   │   └── transports/elh_spi_transport.h
│   └── src/
│       ├── elh_driver.c
│       ├── elh_lvgl.c
│       ├── drivers/elh_st7735_green.c
│       └── transports/elh_spi_transport.c
└── test_project/          ← example app
```

## License

CC0-1.0 — do whatever you want with it.

---

> **A note on AI:** Parts of this project were written with AI assistance. I use it to move faster — I'm not going to pretend otherwise. That said, I care about the quality of what I ship. Everything gets read, understood, and revised. AI is a tool, not a replacement for thinking. This is a passion project and I'd rather spend my time on the interesting problems than the boilerplate.
