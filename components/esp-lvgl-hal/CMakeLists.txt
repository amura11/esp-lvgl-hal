idf_component_register(
    SRC_DIRS
        "./src"
        "./src/drivers"
        "./src/transports"
    INCLUDE_DIRS
        "include"
    PRIV_INCLUDE_DIRS
        "internal"
    REQUIRES driver esp_driver_gpio esp_driver_spi lvgl__lvgl
)
