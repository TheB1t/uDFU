# uDFU

USB bootloader for STM32F0 and STM32F1. It takes about 4 KB of flash, implements DFU 1.1 and
works with `dfu-util`.

uDFU receives an application over USB and writes it to flash. Your project can define four
hooks: the condition that opens DFU, the clock setup, the init of your peripherals and a step
of the main loop.

Written in C with [libopencm3](https://libopencm3.org/) and
[libusb_stm32](https://github.com/dmitrystu/libusb_stm32), builds with PlatformIO.

## Try it

| Env | Board | How to open DFU |
| --- | --- | --- |
| `bluepill_f103c8` | Blue Pill | BOOT1 jumper at 1 |
| `disco_f072rb` | 32F072BDISCOVERY | hold USER at reset |
| `nucleo_f042k6` | NUCLEO-F042K6 | from the application |
| `nucleo_f070rb` | NUCLEO-F070RB | hold the blue button at reset |

Flash uDFU once with an ST-Link:

```bash
pio run -e disco_f072rb -t upload
```

Then flash applications over USB:

```bash
dfu-util -d 0483:df11 -D firmware.bin
```

A board without an application opens DFU at start. An update of uDFU itself needs an ST-Link.

## Add it to your project

```bash
git submodule add https://github.com/TheB1t/uDFU
```

Build it as one more env, together with a file with your hooks:

```ini
[platformio]
src_dir = .

[env:bootloader]
platform = ststm32
framework = libopencm3
board = nucleo_f042k6
platform_packages =
    platformio/framework-cmsis
    platformio/framework-cmsis-stm32f0      ; the family of your chip
lib_deps =
    https://github.com/dmitrystu/libusb_stm32.git#7725b17e889f73792198a029590ccc5080c7c4fd
extra_scripts = pre:uDFU/scripts/env.py
build_src_filter = +<uDFU/src/> +<bootloader/hooks.c>
build_flags =
    -Os -ffunction-sections -fdata-sections -flto
    '-DUDFU_NAME="My board"'
```

`UDFU_USB_VID` and `UDFU_USB_PID` set the USB IDs. The default IDs belong to ST, set your own
for a product.

Hooks can be in C or C++. C++ with `-flto` needs GCC 12: add
`platformio/toolchain-gccarmnoneeabi@~1.120301.0` to `platform_packages`.

## Hooks

Define the ones you need, see [udfu_hooks.h](include/udfu_hooks.h).

| Hook | Called | Default |
| --- | --- | --- |
| `udfu_enter` | at start, `true` opens DFU | `false` |
| `udfu_clock_init` | in DFU, first | HSI48, required on chips without HSI48 |
| `udfu_init` | in DFU, before USB starts | empty |
| `udfu_loop` | in every pass of the main loop, `true` leaves DFU | `false` |

This `hooks.c` turns on the LED of NUCLEO-F042K6 during a download:

```c
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include "udfu_hooks.h"

void udfu_init(void) {
    rcc_periph_clock_enable(RCC_GPIOB);
    gpio_mode_setup(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO3);
}

bool udfu_loop(enum udfu_state state) {
    GPIO_BSRR(GPIOB) = state == UDFU_BUSY ? GPIO3 : GPIO3 << 16;
    return false;
}
```

uDFU polls USB. SysTick, timers and interrupts are available to the hooks. Buttons, a crystal
and the D+ pull-up of Blue Pill are in [examples/](examples/).

## Memory

The layout is in the linker script of the chip, for example
[stm32f072xb.ld](chips/stm32f072xb.ld):

```ld
MEMORY
{
    boot (rx)  : ORIGIN = 0x08000000, LENGTH = 6K
    app  (rx)  : ORIGIN = 0x08001800, LENGTH = 122K
    ram  (rwx) : ORIGIN = 0x20000000, LENGTH = 16K
}

INCLUDE udfu.ld
```

The 6 KB of `boot` include about 2 KB for hooks. For another layout, copy the script to your
project, edit it and set `board_build.ldscript`. The linker checks the page alignment and the
overlap of the regions.

## Your application

- Link it to the start of `app`.
- On Cortex-M0, copy the vector table to RAM and remap it. On Cortex-M3, uDFU sets VTOR.
- To open DFU from the application, write a word to RAM and reset, see
  [udfu.h](include/udfu.h).

## Checks

uDFU reads back every block after the write. On a mismatch `dfu-util` shows an error.

Vector 8 of the application, at offset 0x20, holds the download status: erased during a
download, 0 when it is complete. Cortex-M reserves this vector, and the startup code of CMSIS
and libopencm3 has 0 in it. An application written with an ST-Link has status 0 too.

At start uDFU runs the application if the status is 0, the stack pointer is in RAM and the
reset vector is in `app`. Otherwise it opens DFU, for example after an interrupted download.

Images have no signature and no checksum.

## Other chips

For another STM32F0 or F1 chip, add a linker script to [chips/](chips/) and the page size to
[chip.h](src/chip.h).

libusb_stm32 also supports F3, F4, L0, L1, L4, G4 and more. A port to these families needs a
new flash driver in [app.c](src/app.c): the current one works with equal pages and 16-bit
writes.

## License

[MIT](LICENSE). libopencm3 is LGPL-3.0-or-later, libusb_stm32 is Apache-2.0.
