# Bare Metal STM32 Guides
A collection of guides about how MCUs work: their peripherals and the concepts under the hood. Written mostly for the STM32 family, but many of the ideas apply to any microcontroller.

No CubeIDE or HAL. Everything is built from the reference manual, a linker script and your own startup code.

## Who this is for
- You know C (pointers, bit operations) and want to understand MCUs under the hood
- You'd rather understand the registers than call a library function

## What you need
- **Board:** STM32F411CEU6 "Black Pill" (the guides are tested on this)
- **Programmer:** ST-Link V2
- **Toolchain:** `arm-none-eabi-gcc`, `make`, `openocd`
- **Docs:** [RM0383 reference manual](https://www.st.com/resource/en/reference_manual/DM00119316-.pdf), [datasheet](https://www.st.com/resource/en/datasheet/stm32f411ce.pdf)

## Contents
| # | Guide | What you'll learn |
|---|-------|-------------------|
| 1 | [Zero to Main](./01-zero-to-main) | What happens before `main` function: booting, vector table, startup code, linker script |
| 2 | [Clocks](./02-clocks/) | HSE, PLL, flash latency, bus prescalers |
| 3 | [Timers](./03-timers/) | will be added |
| 4 | [USART](./04-usart/) | will be added |
| 5 | [I2C](./05-i2c/) | will be added |

Each guide has its own folder with the explanation and working code.

## Contributing / feedback
Found a mistake or something unclear? Open an issue!!

## License
MIT
