# ESP32-S3 lessons

Start new work in [main/main.c](main/main.c). The default firmware has an empty
`app_main()`. [Exercises/](Exercises/) holds previous lessons, their notes and tests.

From an initialized ESP-IDF terminal, build a lesson with its name below:

~~~powershell
idf.py -D EXERCISE=uart_button_link build
~~~

Return to the starter before writing a new exercise:

~~~powershell
idf.py -D EXERCISE= build
~~~

The selection stays in the build directory's CMake cache. For a new build
directory, the default is the starter. The selector generates a separate entry
point in the build directory, so main/main.c remains available for new work.

| Build selection | Files and notes | Topic and connections |
| --- | --- | --- |
| `nonblocking_blink` | [nonblocking_blink](Exercises/nonblocking_blink/) | Timer-driven LEDs on GPIO4/5/6, buttons on GPIO7/8 |
| `fan_timer` | [fan_timer](Exercises/fan_timer/) | Periodic fan output on GPIO4 |
| `button_fsm` | [button_fsm](Exercises/button_fsm/) | Debounce and press events, button GPIO4, LED GPIO5 |
| `debounce_1` through `debounce_4` | [debounce](Exercises/debounce/) | Four alternative implementations, button GPIO4 with external pull-up |
| `traffic_light` | [traffic_light](Exercises/traffic_light/) | State machine, LEDs on GPIO4/5/6 |
| `pwm_adc` | [PWM and ADC](Exercises/pwm_adc/README.md) | PWM/RC measurement |
| `ldr_light` | [ldr_light](Exercises/ldr_light/) | ADC moving average and LED hysteresis |
| `adc_calibration` | [ADC calibration](Exercises/adc_calibration/README.md) | Raw and calibrated potentiometer readings |
| `uart_button_link` | [UART button link](Exercises/uart_button_link/README.md) | ESP32–STM32 button-to-LED link |
| `rtc_oled` | [RTC and OLED](Exercises/rtc_oled/) | DS1307 date and time on an SSD1306, I²C on GPIO15/16 (requires the exercise app sources) |
| `spi_frames` or `spi_struct` | [SPI link](Exercises/spi_link/README.md) | Two matching ESP32–STM32 SPI variants |

Each lesson keeps its original pin assignments. Consult its notes and source
before connecting a board. Only the selected lesson is compiled.

The portable UART debounce test runs on the computer:

~~~powershell
./Exercises/uart_button_link/tests/run.ps1 -Compiler <path-to-native-gcc.exe>
~~~

Build output and local IDE settings are ignored by Git. Add a new lesson under
Exercises/ when archiving it, and return the default application to a starter.
