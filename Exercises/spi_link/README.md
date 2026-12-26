# ESP32-S3 to STM32 SPI

Select the same variant on both boards. The STM32 setup is in
`Exercises/spi_link/README.md` in the STM32 repository.

| Signal | ESP32-S3 | STM32 |
| --- | --- | --- |
| SCLK | GPIO12 | PA5 |
| MOSI | GPIO11 | PA7 |
| MISO | GPIO13 | PA6 |
| CS / NSS | GPIO10 | PA4 |
| READY | GPIO9 | PA8 |
| Ground | GND | GND |

Both variants use SPI mode 0 at 100 kHz. The six-byte exchange waits for READY
and returns the STM32 response to the previous request. The struct exchange
sends one sequence byte, waits 10 ms, and clocks out the 16-byte STM32 reply
using a second CS assertion. It uses the native struct layout on these boards.

Build from an initialized ESP-IDF terminal in the repository root:

~~~powershell
idf.py -D EXERCISE=spi_frames build
~~~

Use `EXERCISE=spi_struct` for the sequence-byte and struct variant.
Return to the starter with `idf.py -D EXERCISE= build`.