// This file is part of the CircuitPython project: https://circuitpython.org
//
// SPDX-FileCopyrightText: Copyright (c) 2020 Scott Shawcroft for Adafruit Industries
//
// SPDX-License-Identifier: MIT

#include "supervisor/board.h"
#include "mpconfigboard.h"
#include "shared-bindings/board/__init__.h"
#include "shared-bindings/dotclockframebuffer/DotClockFramebuffer.h"
#include "shared-bindings/framebufferio/FramebufferDisplay.h"
#include "shared-bindings/microcontroller/Pin.h"
#include "shared-module/displayio/__init__.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_rom_sys.h"

// 3-wire SPI pins for ST7701S initialization
#define TFT_CS_PIN   GPIO_NUM_0
#define TFT_SCK_PIN  GPIO_NUM_2
#define TFT_MOSI_PIN GPIO_NUM_1
#define TFT_RST_PIN  GPIO_NUM_16

// Backlight pin
#define TFT_BL_PIN   GPIO_NUM_6

// ST7701S initialization sequence for 320x820 display
// From Waveshare ESP32-S3-LCD-3.16 demo code
// Format: command, length (0x80 flag = delay follows), data bytes, [delay_ms]
static const uint8_t st7701s_init_sequence[] = {
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,  // Command2 BK3 Selection
    0xEF, 1, 0x08,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x10,  // Command2 BK0 Selection
    0xC0, 2, 0xE5, 0x02,                     // Display Line Setting
    0xC1, 2, 0x15, 0x0A,                     // Porch Control
    0xC2, 2, 0x07, 0x02,                     // Inversion & Frame Rate
    0xCC, 1, 0x10,
    0xB0, 16, 0x00, 0x08, 0x51, 0x0D, 0xCE, 0x06, 0x00, 0x08,
             0x08, 0x24, 0x05, 0xD0, 0x0F, 0x6F, 0x36, 0x1F,  // Positive Gamma
    0xB1, 16, 0x00, 0x10, 0x4F, 0x0C, 0x11, 0x05, 0x00, 0x07,
             0x07, 0x18, 0x02, 0xD3, 0x11, 0x6E, 0x34, 0x1F,  // Negative Gamma
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x11,  // Command2 BK1 Selection
    0xB0, 1, 0x4D,                           // Vop Amplitude
    0xB1, 1, 0x37,                           // VCOM Amplitude
    0xB2, 1, 0x87,                           // VGH Voltage
    0xB3, 1, 0x80,
    0xB5, 1, 0x4A,                           // VGL Voltage
    0xB7, 1, 0x85,
    0xB8, 1, 0x21,
    0xB9, 2, 0x00, 0x13,
    0xC0, 1, 0x09,
    0xC1, 1, 0x78,
    0xC2, 1, 0x78,
    0xD0, 1, 0x88,
    0xE0, 0x80 | 3, 0x80, 0x00, 0x02, 100,   // + 100ms delay
    0xE1, 11, 0x0F, 0xA0, 0x00, 0x00, 0x10, 0xA0, 0x00, 0x00, 0x00, 0x60, 0x60,
    0xE2, 13, 0x30, 0x30, 0x60, 0x60, 0x45, 0xA0, 0x00, 0x00, 0x46, 0xA0, 0x00, 0x00, 0x00,
    0xE3, 4, 0x00, 0x00, 0x33, 0x33,
    0xE4, 2, 0x44, 0x44,
    0xE5, 16, 0x0F, 0x4A, 0xA0, 0xA0, 0x11, 0x4A, 0xA0, 0xA0,
             0x13, 0x4A, 0xA0, 0xA0, 0x15, 0x4A, 0xA0, 0xA0,
    0xE6, 4, 0x00, 0x00, 0x33, 0x33,
    0xE7, 2, 0x44, 0x44,
    0xE8, 16, 0x10, 0x4A, 0xA0, 0xA0, 0x12, 0x4A, 0xA0, 0xA0,
             0x14, 0x4A, 0xA0, 0xA0, 0x16, 0x4A, 0xA0, 0xA0,
    0xEB, 7, 0x02, 0x00, 0x4E, 0x4E, 0xEE, 0x44, 0x00,
    0xED, 16, 0xFF, 0xFF, 0x04, 0x56, 0x72, 0xFF, 0xFF, 0xFF,
             0xFF, 0xFF, 0xFF, 0x27, 0x65, 0x40, 0xFF, 0xFF,
    0xEF, 6, 0x08, 0x08, 0x08, 0x40, 0x3F, 0x64,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,  // Command2 BK3 Selection
    0xE8, 2, 0x00, 0x0E,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,  // Exit Command2
    0x11, 0x80, 120,                         // Sleep Out + 120ms delay
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,  // Command2 BK3 Selection
    0xE8, 0x80 | 2, 0x00, 0x0C, 10,         // + 10ms delay
    0xE8, 2, 0x00, 0x00,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,  // Exit Command2
    0x3A, 1, 0x55,                           // RGB565 pixel format
    0x36, 1, 0x00,                           // MADCTL
    0x35, 1, 0x00,                           // Tearing Effect Line ON
    0x29, 0x80, 20,                          // Display On + 20ms delay
    0x00,                                    // End of sequence
};

// Write a 9-bit value over 3-wire SPI (DC bit + 8 data bits)
static void spi_write_9bit(uint8_t data, bool is_command) {
    gpio_set_level(TFT_CS_PIN, 0);

    // First bit is DC (0 = command, 1 = data)
    gpio_set_level(TFT_MOSI_PIN, !is_command);
    gpio_set_level(TFT_SCK_PIN, 1);
    esp_rom_delay_us(1);
    gpio_set_level(TFT_SCK_PIN, 0);
    esp_rom_delay_us(1);

    // Then 8 data bits, MSB first
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(TFT_MOSI_PIN, (data >> i) & 1);
        gpio_set_level(TFT_SCK_PIN, 1);
        esp_rom_delay_us(1);
        gpio_set_level(TFT_SCK_PIN, 0);
        esp_rom_delay_us(1);
    }

    gpio_set_level(TFT_CS_PIN, 1);
}

static void st7701s_send_init_sequence(void) {
    // Configure GPIO pins
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << TFT_CS_PIN) | (1ULL << TFT_SCK_PIN) |
                        (1ULL << TFT_MOSI_PIN) | (1ULL << TFT_RST_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);

    // Set initial states
    gpio_set_level(TFT_CS_PIN, 1);
    gpio_set_level(TFT_SCK_PIN, 0);
    gpio_set_level(TFT_MOSI_PIN, 0);

    // Reset the display
    gpio_set_level(TFT_RST_PIN, 1);
    mp_hal_delay_ms(10);
    gpio_set_level(TFT_RST_PIN, 0);
    mp_hal_delay_ms(10);
    gpio_set_level(TFT_RST_PIN, 1);
    mp_hal_delay_ms(120);

    // Parse and send the init sequence
    const uint8_t *seq = st7701s_init_sequence;
    size_t i = 0;

    while (seq[i] != 0) {
        uint8_t cmd = seq[i++];
        uint8_t length = seq[i++];
        bool has_delay = length & 0x80;
        length &= 0x7F;

        // Send command
        spi_write_9bit(cmd, true);

        // Send data bytes
        for (uint8_t j = 0; j < length; j++) {
            spi_write_9bit(seq[i++], false);
        }

        // Handle delay if present
        if (has_delay) {
            uint8_t delay_ms = seq[i++];
            mp_hal_delay_ms(delay_ms);
        }
    }

    // Keep CS high and RST high after init
    gpio_set_level(TFT_CS_PIN, 1);
    gpio_set_level(TFT_RST_PIN, 1);
}

// RGB data pins - order matches Waveshare demo (B, G, R for data_gpio_nums order)
static const mcu_pin_obj_t *blue_pins[] = {
    &pin_GPIO21, &pin_GPIO5, &pin_GPIO45, &pin_GPIO48, &pin_GPIO47
};
static const mcu_pin_obj_t *green_pins[] = {
    &pin_GPIO14, &pin_GPIO13, &pin_GPIO12, &pin_GPIO11, &pin_GPIO10, &pin_GPIO9
};
static const mcu_pin_obj_t *red_pins[] = {
    &pin_GPIO17, &pin_GPIO46, &pin_GPIO3, &pin_GPIO8, &pin_GPIO18
};

// Use LEDC channel 7 and timer 3 to avoid conflicts with CircuitPython PWM
#define BL_LEDC_CHANNEL LEDC_CHANNEL_7
#define BL_LEDC_TIMER   LEDC_TIMER_3

static void backlight_init(void) {
    // Use PWM (LEDC) for backlight
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = BL_LEDC_TIMER,
        .freq_hz = 5000,  // 5kHz
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK_WITHOUT_ABORT(ledc_timer_config(&timer_conf));

    ledc_channel_config_t ledc_conf = {
        .gpio_num = TFT_BL_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BL_LEDC_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = BL_LEDC_TIMER,
        .duty = 0,  // Full brightness (active-low backlight)
        .hpoint = 0,
    };
    ESP_ERROR_CHECK_WITHOUT_ABORT(ledc_channel_config(&ledc_conf));

    // Explicitly set and update duty (0 = full brightness for active-low)
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BL_LEDC_CHANNEL, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BL_LEDC_CHANNEL);
}

static void display_init(void) {
    // Turn on backlight first using PWM
    backlight_init();

    // Send ST7701S initialization sequence via 3-wire SPI
    st7701s_send_init_sequence();

    // Keep reset pin high and prevent it from being reset
    common_hal_never_reset_pin(&pin_GPIO16);

    // Create the dotclock framebuffer
    dotclockframebuffer_framebuffer_obj_t *framebuffer = &allocate_display_bus_or_raise()->dotclock;
    framebuffer->base.type = &dotclockframebuffer_framebuffer_type;

    common_hal_dotclockframebuffer_framebuffer_construct(
        framebuffer,
        &pin_GPIO40,    // de
        &pin_GPIO39,    // vsync
        &pin_GPIO38,    // hsync
        &pin_GPIO41,    // dclk
        red_pins, MP_ARRAY_SIZE(red_pins),
        green_pins, MP_ARRAY_SIZE(green_pins),
        blue_pins, MP_ARRAY_SIZE(blue_pins),
        18000000,       // frequency (18 MHz)
        320,            // width
        820,            // height
        6, 30, 30, false,   // hsync: pulse, back porch, front porch, idle low
        40, 20, 20, false,  // vsync: pulse, back porch, front porch, idle low
        false,          // de_idle_high
        false,          // pclk_active_high
        false,          // pclk_idle_high
        0               // overscan_left
        );

    // Create the display
    framebufferio_framebufferdisplay_obj_t *display = &allocate_display_or_raise()->framebuffer_display;
    display->base.type = &framebufferio_framebufferdisplay_type;
    common_hal_framebufferio_framebufferdisplay_construct(
        display,
        framebuffer,
        90,     // rotation - 90° counterclockwise
        true    // auto-refresh
        );
}

void board_init(void) {
    display_init();
}

void reset_board(void) {
    // Re-enable backlight after reset (0 = full brightness for active-low)
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BL_LEDC_CHANNEL, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BL_LEDC_CHANNEL);
}

// Use the MP_WEAK supervisor/shared/board.c versions of routines not defined here.
