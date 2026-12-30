#ifndef DS1307_H
#define DS1307_H

#include <stdbool.h>

#include "driver/i2c_master.h"
#include "esp_err.h"

#define DS1307_ADDRESS 0x68

typedef struct
{
    unsigned hours;
    unsigned minutes;
    unsigned seconds;
    unsigned weekday; // 1 = Sun, 7 = Sat
    unsigned day;
    unsigned month;
    unsigned year;
    bool halted;
} ds1307_datetime_t;

esp_err_t ds1307_add_device(i2c_master_bus_handle_t bus, i2c_master_dev_handle_t *device);
esp_err_t ds1307_read_datetime(i2c_master_dev_handle_t device, ds1307_datetime_t *datetime);
esp_err_t ds1307_set_datetime(i2c_master_dev_handle_t device, const ds1307_datetime_t *datetime);
// Call with the seconds from a successful read that reported CH=1.
esp_err_t ds1307_resume(i2c_master_dev_handle_t device, unsigned seconds);

#endif
