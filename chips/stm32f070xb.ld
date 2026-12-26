/* Copyright (c) 2026 TheB1t
   SPDX-License-Identifier: MIT */

MEMORY
{
    boot (rx)  : ORIGIN = 0x08000000, LENGTH = 6K
    app  (rx)  : ORIGIN = 0x08001800, LENGTH = 122K
    ram  (rwx) : ORIGIN = 0x20000000, LENGTH = 16K
}

INCLUDE udfu.ld
