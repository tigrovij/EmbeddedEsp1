idf_component_register(SRCS "main.c"
                            "ldr_light/ldr_light.c"
                            "ldr_light/ldr_light_demo.c"
                       PRIV_REQUIRES esp_adc esp_driver_gpio log
                       INCLUDE_DIRS "")
