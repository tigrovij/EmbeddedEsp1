idf_component_register(SRCS "main.c"
                            "uart_button_link/uart_button_link.c"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_uart esp_timer
                       INCLUDE_DIRS "")
