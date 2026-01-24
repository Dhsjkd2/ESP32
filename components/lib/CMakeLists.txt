idf_component_register(SRCS "TCA8418.c" "ADNS9800.c" "TCA9534.c" "bno055.c" "eeprom.c" "stusb4710.c" "ADNS9800.c"
                        REQUIRES esp_driver_gpio esp_driver_spi
                        INCLUDE_DIRS ".")