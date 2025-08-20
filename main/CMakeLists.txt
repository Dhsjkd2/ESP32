idf_component_register(SRCS "utils.c" "comms_uart.c" "motor_math.c" "main.c" "comms_i2c.c" "kicker.c" "statedefs.c" "PID.c"
                        INCLUDE_DIRS "."
                        REQUIRES lib esp_driver_gpio esp_driver_mcpwm esp_driver_uart esp_driver_gptimer fifo nanopb esp_timer
                        PRIV_REQUIRES esp_driver_i2c)