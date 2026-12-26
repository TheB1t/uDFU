// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/cm3/scb.h>
#include <libopencm3/stm32/flash.h>

#include "app.h"
#include "chip.h"

// Exports PAGE_SIZE to udfu.ld.
__attribute__((used))
static void linker_symbols(void) {
    __asm__ volatile (".global __udfu_page_size\n"
                      ".set __udfu_page_size, %c0" :: "i"(PAGE_SIZE));
}

// Status 0, the stack in RAM, the reset vector is Thumb code in the application.
bool app_is_valid(void) {
    uint32_t sp    = MMIO32(APP_START);
    uint32_t reset = MMIO32(APP_START + 4);

    if (MMIO16(APP_STATUS) != 0)
        return false;
    if (sp <= RAM_START || sp > RAM_END)
        return false;
    if (reset < APP_START || reset >= APP_END)
        return false;

    return reset & 1;
}

void app_run(void) {
#if !defined(STM32F0)   // Cortex-M0 has no VTOR
    SCB_VTOR = APP_START;
#endif

    __asm__ volatile (
        "msr msp, %0\n"
        "bx  %1\n"
        :: "r"(MMIO32(APP_START)), "r"(MMIO32(APP_START + 4))
    );
    __builtin_unreachable();
}

bool app_write_page(uint32_t offset, const uint8_t* data, uint32_t len) {
    uint32_t addr = APP_START + offset;
    bool     ok   = true;

    flash_unlock();
    flash_clear_status_flags();
    flash_erase_page(addr);

    for (uint32_t i = 0; i < len && ok; i += 2) {
        uint16_t value = data[i] | (i + 1 < len ? data[i + 1] : 0xFF) << 8;

        if (addr + i == APP_STATUS)
            continue;
        if (value != 0xFFFF)
            flash_program_half_word(addr + i, value);
        ok = MMIO16(addr + i) == value;
    }
    flash_lock();

    return ok;
}

bool app_finish(void) {
    flash_unlock();
    flash_program_half_word(APP_STATUS, 0);
    flash_lock();

    return MMIO16(APP_STATUS) == 0;
}
