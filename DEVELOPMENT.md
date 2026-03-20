# Development Guide for ESP32 LVGL Driver Component

## Quick Start

### Building and Testing with the Test Project

```bash
# Navigate to the test project
cd test_project

# Set the target (if not already set)
idf.py set-target esp32       # Change to esp32s3, esp32c3, etc. as needed

# Configure the project
idf.py menuconfig

# Build the project
idf.py build

# Flash to device
idf.py -p /dev/ttyUSB0 flash

# Monitor output
idf.py -p /dev/ttyUSB0 monitor

# Or do all three in one command:
idf.py -p /dev/ttyUSB0 flash monitor
```

## Developing the Component

### Adding New Functionality

1. **Create new source files** in `components/esp32-lvgl-driver/src/`:
   ```c
   // components/esp32-lvgl-driver/src/my_driver.c
   #include "esp32_lvgl_driver.h"
   
   // Implementation
   ```

2. **Add public headers** in `components/esp32-lvgl-driver/include/`:
   ```c
   // components/esp32-lvgl-driver/include/my_driver.h
   
   int my_driver_init(void);  // Public API
   ```

3. **Update CMakeLists.txt** if adding new source files:
   ```cmake
   idf_component_register(
       SRCS "src/esp32_lvgl_driver.c" "src/my_driver.c"
       INCLUDE_DIRS "include"
       REQUIRES driver esp_lcd
   )
   ```

### Testing Your Changes

After modifying the component, update the test project's main.c to test your new functionality:

```c
#include "my_driver.h"

void app_main(void)
{
    ESP_LOGI(TAG, "Testing new driver functionality");
    my_driver_init();
    // ... test code
}
```

Then build and flash the test project.

## Using the Component in Another Project

### Method 1: Local Component Reference

In your project's CMakeLists.txt:

```cmake
list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/path/to/esp32-lvgl-driver/components")
```

### Method 2: Copying the Component

Copy the `components/esp32-lvgl-driver` directory to your project's `components/` folder.

## Component Dependencies

The component requires:
- **driver**: ESP-IDF driver component
- **esp_lcd**: ESP-IDF LCD driver component
- **ESP-IDF v4.4 or later**

Update `components/esp32-lvgl-driver/idf_component.yml` if you need to add more dependencies.

## Build Targets

```bash
# Clean everything
idf.py fullclean

# Clean only app
idf.py clean

# Analyze binary size
idf.py size
```

## Debugging

Enable verbose output during builds:

```bash
idf.py -v build
```

View component information:

```bash
idf.py reconfigure
```

## Documentation

- [ESP-IDF Component Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/usb_host.html#component-components-esp-usb-host-esp_usb_host-idf-component-yml)
- [LVGL Documentation](https://docs.lvgl.io/)
