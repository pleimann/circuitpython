// This file is part of the CircuitPython project: https://circuitpython.org
//
// SPDX-FileCopyrightText: Copyright (c) 2020 Scott Shawcroft for Adafruit Industries
//
// SPDX-License-Identifier: MIT

#include "py/objtuple.h"
#include "shared-bindings/board/__init__.h"
#include "shared-module/displayio/__init__.h"

static const mp_rom_obj_tuple_t tft_r_pins = {
    {&mp_type_tuple},
    5,
    {
        MP_ROM_PTR(&pin_GPIO1),
        MP_ROM_PTR(&pin_GPIO2),
        MP_ROM_PTR(&pin_GPIO42),
        MP_ROM_PTR(&pin_GPIO41),
        MP_ROM_PTR(&pin_GPIO40),
    }};

static const mp_rom_obj_tuple_t tft_g_pins = {
    {&mp_type_tuple},
    6,
    {
        MP_ROM_PTR(&pin_GPIO39),
        MP_ROM_PTR(&pin_GPIO0),
        MP_ROM_PTR(&pin_GPIO45),
        MP_ROM_PTR(&pin_GPIO48),
        MP_ROM_PTR(&pin_GPIO47),
        MP_ROM_PTR(&pin_GPIO21),
    }};

static const mp_rom_obj_tuple_t tft_b_pins = {
    {&mp_type_tuple},
    5,
    {
        MP_ROM_PTR(&pin_GPIO14),
        MP_ROM_PTR(&pin_GPIO38),
        MP_ROM_PTR(&pin_GPIO18),
        MP_ROM_PTR(&pin_GPIO17),
        MP_ROM_PTR(&pin_GPIO10),
    }};

static const mp_rom_map_elem_t tft_pins_table[] = {
    {MP_ROM_QSTR(MP_QSTR_de), MP_ROM_PTR(&pin_GPIO5)},
    {MP_ROM_QSTR(MP_QSTR_vsync), MP_ROM_PTR(&pin_GPIO3)},
    {MP_ROM_QSTR(MP_QSTR_hsync), MP_ROM_PTR(&pin_GPIO46)},
    {MP_ROM_QSTR(MP_QSTR_dclk), MP_ROM_PTR(&pin_GPIO7)},
    {MP_ROM_QSTR(MP_QSTR_red), MP_ROM_PTR(&tft_r_pins)},
    {MP_ROM_QSTR(MP_QSTR_green), MP_ROM_PTR(&tft_g_pins)},
    {MP_ROM_QSTR(MP_QSTR_blue), MP_ROM_PTR(&tft_b_pins)},
};
MP_DEFINE_CONST_DICT(tft_pins_dict, tft_pins_table);

static const mp_rom_map_elem_t tft_timings_table[] = {
    {MP_ROM_QSTR(MP_QSTR_frequency), MP_ROM_INT(14000000)},
    {MP_ROM_QSTR(MP_QSTR_width), MP_ROM_INT(800)},
    {MP_ROM_QSTR(MP_QSTR_height), MP_ROM_INT(480)},
    {MP_ROM_QSTR(MP_QSTR_hsync_pulse_width), MP_ROM_INT(10)},
    {MP_ROM_QSTR(MP_QSTR_hsync_back_porch), MP_ROM_INT(10)},
    {MP_ROM_QSTR(MP_QSTR_hsync_front_porch), MP_ROM_INT(20)},
    {MP_ROM_QSTR(MP_QSTR_hsync_idle_low), MP_ROM_TRUE},
    {MP_ROM_QSTR(MP_QSTR_vsync_pulse_width), MP_ROM_INT(10)},
    {MP_ROM_QSTR(MP_QSTR_vsync_back_porch), MP_ROM_INT(10)},
    {MP_ROM_QSTR(MP_QSTR_vsync_front_porch), MP_ROM_INT(10)},
    {MP_ROM_QSTR(MP_QSTR_vsync_idle_low), MP_ROM_TRUE},
    {MP_ROM_QSTR(MP_QSTR_de_idle_high), MP_ROM_FALSE},
    {MP_ROM_QSTR(MP_QSTR_pclk_active_high), MP_ROM_TRUE},
    {MP_ROM_QSTR(MP_QSTR_pclk_idle_high), MP_ROM_FALSE},
};
MP_DEFINE_CONST_DICT(tft_timings_dict, tft_timings_table);

static const mp_rom_map_elem_t board_module_globals_table[] = {
    CIRCUITPYTHON_BOARD_DICT_STANDARD_ITEMS

    // Display configuration (exposed for manual framebuffer creation if needed)
    {MP_ROM_QSTR(MP_QSTR_TFT_PINS), MP_ROM_PTR(&tft_pins_dict)},
    {MP_ROM_QSTR(MP_QSTR_TFT_TIMINGS), MP_ROM_PTR(&tft_timings_dict)},
    {MP_ROM_QSTR(MP_QSTR_DISPLAY), MP_ROM_PTR(&displays[0].display)},

    // I2C bus pins (directly accessible, also used for touch GT911)
    {MP_ROM_QSTR(MP_QSTR_SCL), MP_ROM_PTR(&pin_GPIO9)},
    {MP_ROM_QSTR(MP_QSTR_SDA), MP_ROM_PTR(&pin_GPIO8)},

    // Touch controller GT911 pins and I2C address
    {MP_ROM_QSTR(MP_QSTR_TOUCH_SCL), MP_ROM_PTR(&pin_GPIO9)},
    {MP_ROM_QSTR(MP_QSTR_TOUCH_SDA), MP_ROM_PTR(&pin_GPIO8)},
    {MP_ROM_QSTR(MP_QSTR_TOUCH_INT), MP_ROM_PTR(&pin_GPIO4)},
    {MP_ROM_QSTR(MP_QSTR_TOUCH_I2C_ADDR), MP_ROM_INT(0x14)},
    // Note: TOUCH_RST is on CH422G EXIO1, controlled via I2C expander

    // SD card SPI pins
    {MP_ROM_QSTR(MP_QSTR_SD_MOSI), MP_ROM_PTR(&pin_GPIO11)},
    {MP_ROM_QSTR(MP_QSTR_SD_SCK), MP_ROM_PTR(&pin_GPIO12)},
    {MP_ROM_QSTR(MP_QSTR_SD_MISO), MP_ROM_PTR(&pin_GPIO13)},
    // Note: SD_CS is on CH422G EXIO4, controlled via I2C expander

    // SPI bus pins (directly accessible)
    {MP_ROM_QSTR(MP_QSTR_MOSI), MP_ROM_PTR(&pin_GPIO11)},
    {MP_ROM_QSTR(MP_QSTR_SCK), MP_ROM_PTR(&pin_GPIO12)},
    {MP_ROM_QSTR(MP_QSTR_MISO), MP_ROM_PTR(&pin_GPIO13)},

    // CAN/RS485 pins
    {MP_ROM_QSTR(MP_QSTR_CAN_TX), MP_ROM_PTR(&pin_GPIO15)},
    {MP_ROM_QSTR(MP_QSTR_CAN_RX), MP_ROM_PTR(&pin_GPIO16)},
    {MP_ROM_QSTR(MP_QSTR_RS485_TX), MP_ROM_PTR(&pin_GPIO15)},
    {MP_ROM_QSTR(MP_QSTR_RS485_RX), MP_ROM_PTR(&pin_GPIO16)},

    // UART pins (directly accessible)
    {MP_ROM_QSTR(MP_QSTR_TX), MP_ROM_PTR(&pin_GPIO43)},
    {MP_ROM_QSTR(MP_QSTR_RX), MP_ROM_PTR(&pin_GPIO44)},

    // Boot button (directly accessible)
    {MP_ROM_QSTR(MP_QSTR_BUTTON), MP_ROM_PTR(&pin_GPIO0)},

    // Bus objects
    {MP_ROM_QSTR(MP_QSTR_I2C), MP_ROM_PTR(&board_i2c_obj)},
    {MP_ROM_QSTR(MP_QSTR_SPI), MP_ROM_PTR(&board_spi_obj)},
};
MP_DEFINE_CONST_DICT(board_module_globals, board_module_globals_table);
