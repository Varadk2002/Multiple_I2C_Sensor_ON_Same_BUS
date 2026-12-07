idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       REQUIRES BMP280 MAX30100
                       PRIV_REQUIRES esp_driver_i2c)