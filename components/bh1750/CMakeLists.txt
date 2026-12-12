if(ESP_PLATFORM)
    idf_component_register(
        SRCS "bh1750.c" "port/esp/bh1750_esp.c"
        INCLUDE_DIRS "include" "port/esp/include"
        PRIV_INCLUDE_DIRS "private_include"
        REQUIRES esp_driver_i2c)
else()
    add_library(bh1750 STATIC bh1750.c)
    target_include_directories(bh1750 PUBLIC include PRIVATE private_include)
endif()
