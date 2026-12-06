idf_component_register(SRCS "main.c"
                            "adc_calibration/adc_calibration_demo.c"
                       PRIV_REQUIRES esp_adc log
                       INCLUDE_DIRS "")
