#include "ds1307.h"

#include <stdint.h>

enum
{
    SECONDS_REGISTER = 0x00,
    CLOCK_HALT_BIT = 0x80,
    MODE_12_HOUR_BIT = 0x40,
    PM_BIT = 0x20,
    TRANSFER_TIMEOUT_MS = 50,
    FIRST_YEAR = 2000,
    LAST_YEAR = 2099,
};

static unsigned from_bcd(uint8_t value)
{
    return (value >> 4) * 10U + (value & 0x0F);
}

static uint8_t to_bcd(unsigned value)
{
    return (uint8_t)(((value / 10) << 4) | (value % 10));
}

static bool valid_bcd(uint8_t value, unsigned max_value)
{
    return (value & 0x0F) <= 9 && from_bcd(value) <= max_value;
}

static unsigned days_in_month(unsigned year, unsigned month)
{
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    // In the supported 2000–2099 range every fourth year is a leap year.
    return days[month - 1] + (month == 2 && year % 4 == 0);
}

static bool valid_date(const ds1307_datetime_t *datetime)
{
    return datetime->year >= FIRST_YEAR && datetime->year <= LAST_YEAR &&
           datetime->month >= 1 && datetime->month <= 12 &&
           datetime->day >= 1 && datetime->day <= days_in_month(datetime->year, datetime->month);
}

static unsigned weekday_for_date(const ds1307_datetime_t *datetime)
{
    const unsigned years = datetime->year - FIRST_YEAR;
    unsigned days_since_2000 = years * 365 + (years + 3) / 4;
    for (unsigned month = 1; month < datetime->month; ++month)
    {
        days_since_2000 += days_in_month(datetime->year, month);
    }

    // 1 January 2000 was Saturday.
    return (6 + days_since_2000 + datetime->day - 1) % 7 + 1;
}

esp_err_t ds1307_add_device(i2c_master_bus_handle_t bus, i2c_master_dev_handle_t *device)
{
    const i2c_device_config_t config =
    {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = DS1307_ADDRESS,
        .scl_speed_hz = 100000,
    };
    return i2c_master_bus_add_device(bus, &config, device);
}

esp_err_t ds1307_read_datetime(i2c_master_dev_handle_t device, ds1307_datetime_t *datetime)
{
    const uint8_t first_register = SECONDS_REGISTER;
    uint8_t registers[7];
    // Read all seven calendar registers from one RTC snapshot.
    esp_err_t result = i2c_master_transmit_receive(device, &first_register, 1,
                                                   registers, sizeof(registers),
                                                   TRANSFER_TIMEOUT_MS);
    if (result != ESP_OK)
    {
        return result;
    }

    const uint8_t seconds = registers[0] & 0x7F;
    const uint8_t minutes = registers[1] & 0x7F;
    const bool mode_12_hour = (registers[2] & MODE_12_HOUR_BIT) != 0;
    const uint8_t hours = registers[2] & (mode_12_hour ? 0x1F : 0x3F);
    const unsigned weekday = registers[3] & 0x07;
    const uint8_t day = registers[4] & 0x3F;
    const uint8_t month = registers[5] & 0x1F;
    const uint8_t year = registers[6];
    if (!valid_bcd(seconds, 59) || !valid_bcd(minutes, 59) ||
        !valid_bcd(hours, mode_12_hour ? 12 : 23) || (mode_12_hour && hours == 0) ||
        weekday == 0 || !valid_bcd(day, 31) || !valid_bcd(month, 12) || !valid_bcd(year, 99))
    {
        return ESP_ERR_INVALID_RESPONSE;
    }

    ds1307_datetime_t value =
    {
        .hours = from_bcd(hours),
        .minutes = from_bcd(minutes),
        .seconds = from_bcd(seconds),
        .weekday = weekday,
        .day = from_bcd(day),
        .month = from_bcd(month),
        .year = FIRST_YEAR + from_bcd(year),
        .halted = (registers[0] & CLOCK_HALT_BIT) != 0,
    };
    if (!valid_date(&value))
    {
        return ESP_ERR_INVALID_RESPONSE;
    }

    if (mode_12_hour)
    {
        const bool pm = (registers[2] & PM_BIT) != 0;
        value.hours = value.hours % 12 + (pm ? 12 : 0);
    }

    *datetime = value;
    return ESP_OK;
}

esp_err_t ds1307_set_datetime(i2c_master_dev_handle_t device, const ds1307_datetime_t *datetime)
{
    if (!valid_date(datetime) || datetime->hours > 23 || datetime->minutes > 59 ||
        datetime->seconds > 59)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // Write all seven calendar registers together, with CH=0 and 24-hour mode.
    const uint8_t data[] =
    {
        SECONDS_REGISTER,
        to_bcd(datetime->seconds),
        to_bcd(datetime->minutes),
        to_bcd(datetime->hours),
        (uint8_t)weekday_for_date(datetime),
        to_bcd(datetime->day),
        to_bcd(datetime->month),
        to_bcd(datetime->year - FIRST_YEAR),
    };
    return i2c_master_transmit(device, data, sizeof(data), TRANSFER_TIMEOUT_MS);
}

esp_err_t ds1307_resume(i2c_master_dev_handle_t device, unsigned seconds)
{
    // Rewrite the same seconds in BCD with CH cleared.
    const uint8_t data[] =
    {
        SECONDS_REGISTER,
        to_bcd(seconds),
    };
    return i2c_master_transmit(device, data, sizeof(data), TRANSFER_TIMEOUT_MS);
}
