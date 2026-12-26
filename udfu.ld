/* Copyright (c) 2026 TheB1t
   SPDX-License-Identifier: MIT */

/* The common part. A script in chips/ or in your project sets three regions and
   includes this file:
     boot  uDFU
     app   the application, dfu-util writes here
     ram   one block of RAM, the last 8 bytes are for the request from include/udfu.h */
REGION_ALIAS("rom", boot)

INCLUDE cortex-m-generic.ld

/* Replaces _stack from cortex-m-generic.ld. Keep it after INCLUDE. */
_stack = ORIGIN(ram) + LENGTH(ram) - 8;

__udfu_app_start = ORIGIN(app);
__udfu_app_end   = ORIGIN(app) + LENGTH(app);
__udfu_ram_start = ORIGIN(ram);
__udfu_ram_end   = ORIGIN(ram) + LENGTH(ram);

/* __udfu_page_size comes from src/app.c. */
ASSERT(ORIGIN(app) % __udfu_page_size == 0 && LENGTH(app) % __udfu_page_size == 0,
       "app must start and end at a flash page")
ASSERT(ORIGIN(boot) + LENGTH(boot) <= ORIGIN(app), "boot and app overlap")
ASSERT(_ebss + 1K <= _stack, "not enough RAM")
