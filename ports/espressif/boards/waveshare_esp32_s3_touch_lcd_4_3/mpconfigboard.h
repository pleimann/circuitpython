// This file is part of the CircuitPython project: https://circuitpython.org
//
// SPDX-FileCopyrightText: Copyright (c) 2019 Scott Shawcroft for Adafruit Industries
//
// SPDX-License-Identifier: MIT

#pragma once

// Micropython setup

#define MICROPY_HW_BOARD_NAME "Waveshare ESP32-S3 Touch LCD 4.3"
#define MICROPY_HW_MCU_NAME "ESP32S3"

#define DEFAULT_I2C_BUS_SCL (&pin_GPIO9)
#define DEFAULT_I2C_BUS_SDA (&pin_GPIO8)

#define CIRCUITPY_BOARD_I2C (1)
#define CIRCUITPY_BOARD_I2C_PIN                  \
    {                                            \
        {                                        \
            .scl = &pin_GPIO9, .sda = &pin_GPIO8 \
        }                                        \
    }

#define CIRCUITPY_BOARD_SPI (1)
#define CIRCUITPY_BOARD_SPI_PIN                                            \
    {                                                                      \
        {                                                                  \
            .clock = &pin_GPIO12, .mosi = &pin_GPIO11, .miso = &pin_GPIO13 \
        }                                                                  \
    }

// UART pins attached to the USB-serial converter chip
#define DEFAULT_UART_BUS_RX (&pin_GPIO36)
#define DEFAULT_UART_BUS_TX (&pin_GPIO37)