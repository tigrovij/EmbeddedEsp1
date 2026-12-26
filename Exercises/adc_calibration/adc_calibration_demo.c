#include "adc_calibration_demo.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define POT_ADC_CHANNEL ADC_CHANNEL_0 // ADC1_CH0 = GPIO1 on ESP32-S3.
#define POT_ADC_ATTEN ADC_ATTEN_DB_12
#define POT_ADC_BITWIDTH ADC_BITWIDTH_12
#define ADC_LEVEL_COUNT 4096
#define ADC_MAX_RAW (ADC_LEVEL_COUNT - 1)
#define ADC_CALIBRATED_RANGE_MAX_MV 2900
#define ADC_NOMINAL_VREF_MV 1100.0
#define ADC_NOMINAL_ATTEN_RATIO 0.25
#define SAMPLE_PERIOD_MS 100
#define HEADER_EVERY_ROWS 30

static const char *const TAG = "adc_calibration";

// Compare two voltage conversions of the same sample, without averaging.
static void print_measurement(int raw, int calibrated_mv)
{
    const double manual_mv = raw * ADC_NOMINAL_VREF_MV /
                             (ADC_LEVEL_COUNT * ADC_NOMINAL_ATTEN_RATIO);
    const char *const status = raw == ADC_MAX_RAW ? "SAT"
        : calibrated_mv > ADC_CALIBRATED_RANGE_MAX_MV ? "RANGE" : "OK";

    // Relative error is undefined when the reference voltage is zero.
    if (calibrated_mv > 0)
    {
        const double error_percent =
            100.0 * fabs(manual_mv - calibrated_mv) / calibrated_mv;
        printf("%4d %14.1f %12d %10.2f %6s\n",
               raw, manual_mv, calibrated_mv, error_percent, status);
    }
    else
    {
        printf("%4d %14.1f %12d %10s %6s\n",
               raw, manual_mv, calibrated_mv, "N/A", status);
    }
}

void adc_calibration_demo_start(void)
{
    adc_oneshot_unit_handle_t adc;
    const adc_oneshot_unit_init_cfg_t unit_config =
    {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_config, &adc));

    const adc_oneshot_chan_cfg_t channel_config =
    {
        .atten = POT_ADC_ATTEN,
        .bitwidth = POT_ADC_BITWIDTH,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, POT_ADC_CHANNEL, &channel_config));

    adc_cali_handle_t calibration;
    const adc_cali_curve_fitting_config_t calibration_config =
    {
        .unit_id = ADC_UNIT_1,
        .chan = POT_ADC_CHANNEL,
        .atten = POT_ADC_ATTEN,
        .bitwidth = POT_ADC_BITWIDTH,
    };
    const esp_err_t calibration_error =
        adc_cali_create_scheme_curve_fitting(&calibration_config, &calibration);
    if (calibration_error != ESP_OK)
    {
        ESP_LOGE(TAG, "Curve Fitting unavailable: %s; no calibrated data to compare",
                 esp_err_to_name(calibration_error));
        ESP_ERROR_CHECK(adc_oneshot_del_unit(adc));
        return;
    }

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\nESP32-S3: GPIO1 / ADC1_CH0, 12 bit, RAW 0..4095, period 100 ms\n");
    printf("Attenuation: 12 dB; nominal Vref: 1100 mV; approximate k: 0.25\n");
    printf("U_manual = RAW * 1100 / (4096 * 0.25);\n");
    printf("Status: SAT = RAW 4095; RANGE = U_cali > 2900 mV;\n");
    printf("Datasheet calibrated accuracy range: 0..2900 mV at this attenuation.\n");
    printf("Error = 100 * abs(U_manual - U_cali) / U_cali; zero U_cali: N/A\n");

    const TickType_t interval = pdMS_TO_TICKS(SAMPLE_PERIOD_MS) > 0
        ? pdMS_TO_TICKS(SAMPLE_PERIOD_MS) : 1;
    TickType_t last_wake = xTaskGetTickCount();
    unsigned rows = 0;
    while (true)
    {
        int raw;
        int calibrated_mv;
        esp_err_t error = adc_oneshot_read(adc, POT_ADC_CHANNEL, &raw);
        if (error == ESP_OK)
        {
            error = adc_cali_raw_to_voltage(calibration, raw, &calibrated_mv);
        }

        if (error == ESP_OK)
        {
            if (rows % HEADER_EVERY_ROWS == 0)
            {
                printf("\n RAW   U_manual(mV)   U_cali(mV)   Error(%%) Status\n");
                printf("---------------------------------------------------\n");
            }
            print_measurement(raw, calibrated_mv);
            rows = (rows + 1) % HEADER_EVERY_ROWS;
        }
        else
        {
            ESP_LOGW(TAG, "Measurement skipped: %s", esp_err_to_name(error));
        }
        xTaskDelayUntil(&last_wake, interval);
    }
}
