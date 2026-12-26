// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// ST NUCLEO-F070RB. The blue button held at reset opens DFU. Wire USB D- to PA11 and D+ to
// PA12.

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

#include "udfu_hooks.h"

bool udfu_enter(void) {
    // The board has a pull-up on the button.
    rcc_periph_clock_enable(RCC_GPIOC);
    bool pressed = !gpio_get(GPIOC, GPIO13);
    rcc_periph_clock_disable(RCC_GPIOC);

    return pressed;
}

// 8 MHz clock from the ST-Link.
void udfu_clock_init(void) {
    rcc_osc_bypass_enable(RCC_HSE);
    rcc_clock_setup_in_hse_8mhz_out_48mhz();
    rcc_set_usbclk_source(RCC_PLL);
}
