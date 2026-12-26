// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// USB DFU 1.1 device.
#pragma once

#include <stdbool.h>
#include "udfu_hooks.h"

void dfu_init(void);
void dfu_poll(void);
enum udfu_state dfu_state(void);

// True after a complete download, the chip can reset.
bool dfu_done(void);
