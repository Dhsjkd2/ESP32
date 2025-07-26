idf_component_register(SRCS "bno055.c" "eeprom.c" "stusb4710.c"
                        REQUIRES esp_driver_gpio
                        INCLUDE_DIRS ".")