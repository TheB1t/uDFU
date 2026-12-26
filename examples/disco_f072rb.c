// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// ST 32F072BDISCOVERY. USER held at reset opens DFU. Green: idle, blue: download, red: error.

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

#include "udfu_hooks.h"

#define RED     GPIO6
#define BLUE    GPIO7
#define GREEN   GPIO9

bool udfu_enter(void) {
    rcc_periph_clock_enable(RCC_GPIOA);
    gpio_mode_setup(GPIOA, GPIO_MODE_INPUT, GPIO_PUPD_PULLDOWN, GPIO0);
    for (volatile int i = 0; i < 10000; i++) { }    // let the pull settle
    bool pressed = gpio_get(GPIOA, GPIO0);

    // Restore the reset state of the port.
    rcc_periph_reset_pulse(RST_GPIOA);
    rcc_periph_clock_disable(RCC_GPIOA);

    return pressed;
}

void udfu_init(void) {
    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_mode_setup(GPIOC, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO6 | GPIO7 | GPIO9);
}

bool udfu_loop(enum udfu_state state) {
    uint32_t on = state == UDFU_IDLE ? GREEN : state == UDFU_BUSY ? BLUE : RED;
    GPIO_BSRR(GPIOC) = (GREEN | BLUE | RED) << 16 | on;     // set wins over clear

    return false;
}
