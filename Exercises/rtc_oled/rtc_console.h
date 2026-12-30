#ifndef RTC_CONSOLE_H
#define RTC_CONSOLE_H

#include "driver/i2c_master.h"

void rtc_console_init(void);
void rtc_console_poll(i2c_master_dev_handle_t device);

#endif
