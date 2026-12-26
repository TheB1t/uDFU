// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Hooks of uDFU. Define the ones you need in your project, in C or C++. The defaults are in
// src/hooks.c.
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

enum udfu_state {
    UDFU_IDLE,      // waits for dfu-util
    UDFU_BUSY,      // downloads
    UDFU_ERROR,     // the last download failed
};

// Called at start, on the reset clock. true opens DFU. Before returning false, restore the
// reset state of the peripherals: the application starts next.
bool udfu_enter(void);

// Sets up the clocks, with 48 MHz for USB. The default uses HSI48. Chips without HSI48 need
// this hook.
void udfu_clock_init(void);

// Called in DFU, after udfu_clock_init() and before USB starts.
void udfu_init(void);

// Called in every pass of the main loop, between USB polls. Keep it short. true leaves DFU
// with a reset.
bool udfu_loop(enum udfu_state state);

#ifdef __cplusplus
}
#endif
