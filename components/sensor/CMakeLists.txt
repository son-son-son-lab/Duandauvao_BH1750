idf_component_register(SRCS "sensor.c" "sensor_bh1750.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2c
                       PRIV_REQUIRES bh1750 i2c_bus freertos)
