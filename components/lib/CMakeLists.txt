idf_component_register(SRCS "bno055.c" "eeprom.c"
                        REQUIRES esp_driver_gpio
                        INCLUDE_DIRS ".")