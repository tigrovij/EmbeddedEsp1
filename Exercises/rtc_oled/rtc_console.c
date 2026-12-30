#include "rtc_console.h"

#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "ds1307.h"
#include "esp_log.h"

static const char *TAG = "rtc_oled";
static bool console_available;

// Enables nonblocking command input and prints the SET command format.
void rtc_console_init(void)
{
    console_available = fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK) == 0;
    if (console_available)
    {
        ESP_LOGI(TAG, "Use SET YYYY-MM-DD HH:MM:SS to set local date and time");
    }
    else
    {
        ESP_LOGW(TAG, "Serial input unavailable");
    }
}

// Parses a complete SET command and writes the local date and time to the DS1307.
static void set_from_command(i2c_master_dev_handle_t device, const char *line)
{
    ds1307_datetime_t datetime = {0};
    int end = 0;
    if (sscanf(line, "SET %4u-%2u-%2u %2u:%2u:%2u%n",
               &datetime.year, &datetime.month, &datetime.day,
               &datetime.hours, &datetime.minutes, &datetime.seconds, &end) != 6 ||
        end != 23 || line[end] != '\0')
    {
        ESP_LOGW(TAG, "Use SET YYYY-MM-DD HH:MM:SS");
        return;
    }

    const esp_err_t result = ds1307_set_datetime(device, &datetime);
    if (result == ESP_OK)
    {
        ESP_LOGI(TAG, "DS1307 date and time set");
    }
    else
    {
        ESP_LOGW(TAG, "DS1307 set failed: %s", esp_err_to_name(result));
    }
}

// Collects complete serial lines without blocking the clock and discards oversized input.
void rtc_console_poll(i2c_master_dev_handle_t device)
{
    if (!console_available)
    {
        return;
    }


    static char line[24];
    static size_t length;
    static bool discard;
    char input[64];
    const ssize_t received = read(STDIN_FILENO, input, sizeof(input));
    for (ssize_t index = 0; index < received; ++index)
    {
        const char character = input[index];
        if (character == '\r' || character == '\n')
        {
            if (discard)
            {
                ESP_LOGW(TAG, "Use SET YYYY-MM-DD HH:MM:SS");
            }
            else if (length != 0)
            {
                line[length] = '\0';
                set_from_command(device, line);
            }
            length = 0;
            discard = false;
        }
        else if (!discard)
        {
            if (length == sizeof(line) - 1 || character == '\0')
            {
                discard = true;
            }
            else
            {
                line[length++] = character;
            }
        }
    }
}
