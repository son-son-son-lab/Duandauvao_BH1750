idf_component_register(SRCS "app_main.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES app_console buttons i2c_bus sensor telemetry wifi_sta
                                     nvs_flash esp_driver_gpio esp_driver_i2c)
