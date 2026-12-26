// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/cm3/scb.h>

#include "app.h"
#include "dfu.h"
#include "udfu.h"
#include "udfu_hooks.h"

static bool should_stay(void) {
    if (UDFU_REQUEST_SLOT(RAM_END) == UDFU_REQUEST) {
        UDFU_REQUEST_SLOT(RAM_END) = 0;
        return true;
    }

    return udfu_enter() || !app_is_valid();
}

int main(void) {
    if (!should_stay())
        app_run();

    udfu_clock_init();
    udfu_init();
    dfu_init();

    do {
        dfu_poll();
    } while (!udfu_loop(dfu_state()) && !dfu_done());

    // Time for the last reply to reach the host.
    for (volatile int i = 0; i < 200000; i++) { }
    scb_reset_system();
}
