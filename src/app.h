// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// The application in flash.
#pragma once

#include <stdbool.h>
#include <stdint.h>

// From the linker script, see udfu.ld.
extern const uint8_t __udfu_app_start[];
extern const uint8_t __udfu_app_end[];
extern const uint8_t __udfu_ram_start[];
extern const uint8_t __udfu_ram_end[];

#define APP_START       ((uint32_t)__udfu_app_start)
#define APP_END         ((uint32_t)__udfu_app_end)
#define RAM_START       ((uint32_t)__udfu_ram_start)
#define RAM_END         ((uint32_t)__udfu_ram_end)

// Download status in vector 8, which Cortex-M reserves. Erased during a download, 0 when it is
// complete. Startup code has 0 here.
#define APP_STATUS      (APP_START + 0x20)

bool app_is_valid(void);
_Noreturn void app_run(void);

// Erases one page, writes a block to its start and reads it back. The status stays erased.
bool app_write_page(uint32_t offset, const uint8_t* data, uint32_t len);

// Sets the status.
bool app_finish(void);
