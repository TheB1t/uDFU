// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Chip parameters. The memory layouts are in chips/*.ld.
#pragma once

#if defined(STM32F042x6) || defined(STM32F070x6) || \
    defined(STM32F102x6) || defined(STM32F102xB) || \
    defined(STM32F103x6) || defined(STM32F103xB)
#define PAGE_SIZE       1024
#elif defined(STM32F070xB) || defined(STM32F072xB) || \
      defined(STM32F103xE) || defined(STM32F103xG)
#define PAGE_SIZE       2048
#else
#error "uDFU: set PAGE_SIZE of this chip here"
#endif

#if defined(STM32F042x6) || defined(STM32F072xB)
#define CHIP_HAS_HSI48
#endif
