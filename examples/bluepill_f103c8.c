// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Blue Pill. The BOOT1 jumper opens DFU, the LED blinks fast during a download.

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

#include "udfu_hooks.h"

static volatile uint32_t ms = 0;

void sys_tick_handler(void) {
    ms++;
}

bool udfu_enter(void) {
    // PB2 is a floating input after reset, the pull resistor is on the board.
    rcc_periph_clock_enable(RCC_GPIOB);
    bool jumper = gpio_get(GPIOB, GPIO2);
    rcc_periph_clock_disable(RCC_GPIOB);

    return jumper;
}

void udfu_clock_init(void) {
    rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);
}

void udfu_init(void) {
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_set_mode(GPIOC, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO13);

    // D+ has a fixed pull-up. D+ held low is a disconnect for the host.
    gpio_clear(GPIOA, GPIO12);
    gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO12);
    for (volatile int i = 0; i < 100000; i++) { }   // 10 ms or more
    gpio_set_mode(GPIOA, GPIO_MODE_INPUT, GPIO_CNF_INPUT_FLOAT, GPIO12);

    systick_set_frequency(1000, rcc_ahb_frequency);
    systick_interrupt_enable();
    systick_counter_enable();
}

bool udfu_loop(enum udfu_state state) {
    bool lit = state == UDFU_IDLE ? ms & 512 : state == UDFU_BUSY ? ms & 64 : true;
    GPIO_BSRR(GPIOC) = lit ? GPIO13 << 16 : GPIO13;     // active low

    return false;
}
