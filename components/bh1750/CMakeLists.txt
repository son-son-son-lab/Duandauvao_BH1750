if(ESP_PLATFORM)
    idf_component_register(
        SRCS "bh1750.c"
        INCLUDE_DIRS "include"
        PRIV_INCLUDE_DIRS "private_include")
else()
    add_library(bh1750 STATIC bh1750.c)
    target_include_directories(bh1750 PUBLIC include PRIVATE private_include)
endif()
