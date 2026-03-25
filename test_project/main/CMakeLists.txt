idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp-lvgl-hal
                       PRIV_REQUIRES lvgl__lvgl)
