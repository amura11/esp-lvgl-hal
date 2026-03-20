# ESP32 LVGL Driver Component Library

This project is organized as an ESP-IDF component library with an accompanying test project.

## Project Structure

```
esp32-lvgl-driver/
├── components/
│   └── esp32-lvgl-driver/          # Main component library
│       ├── CMakeLists.txt          # Component build configuration
│       ├── idf_component.yml       # Component manifest
│       ├── include/
│       │   └── esp32_lvgl_driver.h # Public API headers
│       └── src/
│           └── esp32_lvgl_driver.c # Component implementation
│
├── test_project/                    # Test application
│   ├── CMakeLists.txt              # Project build configuration
│   ├── main/
│   │   ├── CMakeLists.txt          # Main component configuration
│   │   └── main.c                  # Test application entry point
│   └── sdkconfig                   # ESP-IDF configuration (auto-generated)
│
├── main/                            # Original project (reference)
│   ├── CMakeLists.txt
│   └── main.c
│
├── CMakeLists.txt                  # Root project configuration
└── README.md                        # This file
```

## Using the Component Library

### Option 1: Use Component in Your Own Project

To use this component in your own ESP-IDF project, add the parent directory to your CMakeLists.txt:

```cmake
list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../esp32-lvgl-driver/components")
```

Then include it in your component dependencies:
- In your component's CMakeLists.txt: `REQUIRES esp32-lvgl-driver`
- In your code: `#include "esp32_lvgl_driver.h"`

### Option 2: Use the Test Project

To test the component against a real ESP32:

```bash
cd test_project
idf.py set-target esp32      # Or your target: esp32s3, esp32c3, etc.
idf.py menuconfig            # Configure as needed
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

## Building the Component

The component is built as part of your main project. To see the component included:

```bash
idf.py reconfigure
```

This will build the `esp32-lvgl-driver` component with your application.

## Component Development

To add new driver functionality:

1. Add source files to `components/esp32-lvgl-driver/src/`
2. Add public headers to `components/esp32-lvgl-driver/include/`
3. Update `components/esp32-lvgl-driver/CMakeLists.txt` if adding new sources
4. Test using the test project

## API Reference

See `components/esp32-lvgl-driver/include/esp32_lvgl_driver.h` for the public API.

## License

SPDX-License-Identifier: CC0-1.0
