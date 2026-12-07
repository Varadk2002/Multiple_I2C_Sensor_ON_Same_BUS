idf_component_register(SRCS "src/BMP280.c"
                       INCLUDE_DIRS "inc"
                       REQUIRES esp_driver_i2c)