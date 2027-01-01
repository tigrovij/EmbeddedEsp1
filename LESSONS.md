# ESP32-S3 lessons

The firmware starts in [main/main.c](main/main.c). Build it with `idf.py build` from an initialized ESP-IDF terminal.

[Exercises/](Exercises/) holds lesson code, notes and tests. To run an archived
exercise, call its entry function from `app_main()` and update the source files,
include directories and component dependencies in [main/CMakeLists.txt](main/CMakeLists.txt).

Reusable drivers live in [components/](components/). Add `ds1307` or `ssd1306`
to the component's `PRIV_REQUIRES` and include its public header.

To scan an initialized ESP-IDF I²C master bus, add `i2c_scan` to `PRIV_REQUIRES`, include `i2c_scan.h`, and call `i2c_scan_run(bus)`.

| Lesson | Files and notes | Topic and connections |
| --- | --- | --- |
| `nonblocking_blink` | [nonblocking_blink](Exercises/nonblocking_blink/) | Timer-driven LEDs on GPIO4/5/6, buttons on GPIO7/8 |
| `fan_timer` | [fan_timer](Exercises/fan_timer/) | Periodic fan output on GPIO4 |
| `button_fsm` | [button_fsm](Exercises/button_fsm/) | Debounce and press events, button GPIO4, LED GPIO5 |
| `debounce` | [debounce](Exercises/debounce/) | Four alternative implementations, button GPIO4 with external pull-up |
| `traffic_light` | [traffic_light](Exercises/traffic_light/) | State machine, LEDs on GPIO4/5/6 |
| `pwm_adc` | [PWM and ADC](Exercises/pwm_adc/README.md) | PWM/RC measurement |
| `ldr_light` | [ldr_light](Exercises/ldr_light/) | ADC moving average and LED hysteresis |
| `adc_calibration` | [ADC calibration](Exercises/adc_calibration/README.md) | Raw and calibrated potentiometer readings |
| `uart_button_link` | [UART button link](Exercises/uart_button_link/README.md) | ESP32–STM32 button-to-LED link |
| `rtc_oled` | `Exercises/rtc_oled/` | DS1307 date and time and BME280 weather on an SSD1306, I²C on GPIO15/16 |
| `spi_link` | [SPI link](Exercises/spi_link/README.md) | Two matching ESP32–STM32 SPI variants |

Each lesson keeps its original pin assignments. Consult its notes and source
before connecting a board.

The portable UART debounce test runs on the computer:

~~~powershell
./Exercises/uart_button_link/tests/run.ps1 -Compiler <path-to-native-gcc.exe>
~~~

Build output and local IDE settings are ignored by Git. Archive completed lessons under
Exercises/.
