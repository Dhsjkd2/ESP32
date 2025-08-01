idf_component_register(SRCS "utils.c" "comms_uart.c" "motor_math.c" "main.c" "comms_i2c.c" "kicker.c" "statemachine.c" "statedefs.c"
                        INCLUDE_DIRS "."
                        REQUIRES lib esp_driver_gpio esp_driver_mcpwm esp_driver_uart esp_driver_gptimer fifo nanopb
                        PRIV_REQUIRES esp_driver_i2c)