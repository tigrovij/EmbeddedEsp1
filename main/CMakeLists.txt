idf_component_register(SRCS "main.c"
                            "traffic_light/traffic_light_fsm.c"
                            "traffic_light/traffic_light_demo.c"
                       PRIV_REQUIRES esp_driver_gpio esp_timer log
                       INCLUDE_DIRS "")
