idf_component_register(SRCS main.cpp sensor_uart.cpp console_log.cpp
                            status_led.cpp
                       REQUIRES tfmini indicator sensor_app esp_driver_uart
                                esp_driver_gpio esp_timer)
