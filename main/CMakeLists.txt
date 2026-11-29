idf_component_register(SRCS "main.c" "pwm_adc/pwm_adc.c"
                       PRIV_REQUIRES esp_adc esp_driver_ledc
                       INCLUDE_DIRS "")
