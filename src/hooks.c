// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Default hooks. A function with the same name in the project replaces the default one.

#include "chip.h"
#include "udfu_hooks.h"

#define WEAK __attribute__((weak))

WEAK bool udfu_enter(void) {
    return false;
}

WEAK void udfu_init(void) {
}

WEAK bool udfu_loop(enum udfu_state state) {
    (void)state;
    return false;
}

#if defined(CHIP_HAS_HSI48)
#include <libopencm3/stm32/crs.h>
#include <libopencm3/stm32/rcc.h>

// CRS tunes HSI48 by the USB frames.
WEAK void udfu_clock_init(void) {
    rcc_clock_setup_in_hsi48_out_48mhz();
    crs_autotrim_usb_enable();
}
#endif
