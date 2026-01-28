// This file is part of the CircuitPython project: https://circuitpython.org
//
// SPDX-FileCopyrightText: Copyright (c) 2020 Scott Shawcroft for Adafruit Industries
//
// SPDX-License-Identifier: MIT

#include "supervisor/board.h"
#include "mpconfigboard.h"
#include "shared-bindings/microcontroller/Pin.h"

void board_init(void) {
    // Display initialization is done in Python using dotclockframebuffer
    // The ST7701S display requires a 3-wire SPI init sequence before use
}

// Use the MP_WEAK supervisor/shared/board.c versions of routines not defined here.
