// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Reboot from the application into uDFU:
//
//     UDFU_REQUEST_SLOT(0x20004000) = UDFU_REQUEST;
//     scb_reset_system();
//
// The slot is the last word of SRAM. Leave the last 8 bytes of SRAM out of the linker
// script of the application.
#pragma once

#include <stdint.h>

#define UDFU_REQUEST                0xB007F00Du
// ram_end is the first address after SRAM.
#define UDFU_REQUEST_SLOT(ram_end)  (*(volatile uint32_t*)((ram_end) - 4u))
