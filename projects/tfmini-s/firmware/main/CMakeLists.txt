idf_component_register(SRCS main.cpp console_log.cpp
                       REQUIRES tfmini indicator sensor_app sensor_uart
                                status_led esp_timer)
