# SPDX-FileCopyrightText: 2024 Waveshare ESP32-S3-LCD-3.16 Example
# SPDX-License-Identifier: MIT
#
# Example code for Waveshare ESP32-S3-LCD-3.16 with ST7701S display
# Copy this file to CIRCUITPY as code.py
#
# The display requires a 3-wire SPI initialization sequence before the
# RGB parallel interface can be used.

import board
import busio
import dotclockframebuffer
import framebufferio
import displayio
import time

# Release any existing displays
displayio.release_displays()

# ST7701S initialization sequence for the 320x820 display
# Format: command byte, then length byte (with 0x80 flag for delay),
# then data bytes, then delay value if flagged
#
# Based on ESPHome configuration and ST7701S datasheet
# CMD2 BK0 = 0xFF, 0x77, 0x01, 0x00, 0x00, 0x10
# CMD2 BK1 = 0xFF, 0x77, 0x01, 0x00, 0x00, 0x11
# CMD2 BK3 = 0xFF, 0x77, 0x01, 0x00, 0x00, 0x13

init_sequence = bytes([
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,  # Command2 BK3 Selection
    0xEF, 1, 0x08,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x10,  # Command2 BK0 Selection
    0xC0, 2, 0xE5, 0x02,  # Display Line Setting
    0xC1, 2, 0x15, 0x0A,  # Porch Control
    0xC2, 2, 0x07, 0x02,  # Inversion Selection & Frame Rate Control
    0xCC, 1, 0x10,        # Unknown
    0xB0, 16, 0x00, 0x11, 0x19, 0x0C, 0x10, 0x06, 0x07, 0x0A,
             0x09, 0x22, 0x04, 0x10, 0x0E, 0x28, 0x30, 0x1C,  # Positive Gamma
    0xB1, 16, 0x00, 0x12, 0x19, 0x0D, 0x10, 0x04, 0x06, 0x07,
             0x09, 0x22, 0x05, 0x13, 0x11, 0x28, 0x30, 0x1C,  # Negative Gamma
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x11,  # Command2 BK1 Selection
    0xB0, 1, 0x6D,        # Vop Amplitude
    0xB1, 1, 0x37,        # VCOM Amplitude
    0xB2, 1, 0x81,        # VGH Voltage
    0xB3, 1, 0x80,
    0xB5, 1, 0x43,        # VGL Voltage
    0xB7, 1, 0x85,
    0xB8, 1, 0x20,
    0xC1, 1, 0x78,
    0xC2, 1, 0x78,
    0xD0, 1, 0x88,
    0xE0, 3, 0x00, 0x00, 0x02,
    0xE1, 11, 0x03, 0xA0, 0x00, 0x00, 0x04, 0xA0, 0x00, 0x00, 0x00, 0x20, 0x20,
    0xE2, 13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xE3, 4, 0x00, 0x00, 0x11, 0x00,
    0xE4, 2, 0x22, 0x00,
    0xE5, 16, 0x05, 0xEC, 0xA0, 0xA0, 0x07, 0xEE, 0xA0, 0xA0,
             0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xE6, 4, 0x00, 0x00, 0x11, 0x00,
    0xE7, 2, 0x22, 0x00,
    0xE8, 16, 0x06, 0xED, 0xA0, 0xA0, 0x08, 0xEF, 0xA0, 0xA0,
             0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xEB, 7, 0x00, 0x00, 0x40, 0x40, 0x00, 0x00, 0x00,
    0xED, 16, 0xFF, 0xFF, 0xFF, 0xBA, 0x0A, 0xBF, 0x45, 0xFF,
             0xFF, 0x54, 0xFB, 0xA0, 0xAB, 0xFF, 0xFF, 0xFF,
    0xEF, 6, 0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,  # Command2 BK3 Selection
    0xE8, 2, 0x00, 0x0E,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,  # Exit Command2
    0x11, 0x80, 120,                         # Sleep Out + 120ms delay
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,  # Command2 BK3 Selection
    0xE8, 2, 0x00, 0x0C,
    0xE8, 0x80 | 2, 0x00, 0x00, 10,         # + 10ms delay
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,  # Exit Command2
    0x29, 0x80, 20,                          # Display On + 20ms delay
    0,  # End of sequence
])

# Initialize the 3-wire SPI for ST7701S configuration
# Note: This uses bit-banging since ST7701 uses 9-bit SPI (1 DC bit + 8 data)
def send_init_sequence(cs_pin, sck_pin, mosi_pin, rst_pin, init_seq):
    import digitalio

    cs = digitalio.DigitalInOut(cs_pin)
    cs.direction = digitalio.Direction.OUTPUT
    cs.value = True

    sck = digitalio.DigitalInOut(sck_pin)
    sck.direction = digitalio.Direction.OUTPUT
    sck.value = False

    mosi = digitalio.DigitalInOut(mosi_pin)
    mosi.direction = digitalio.Direction.OUTPUT
    mosi.value = False

    rst = digitalio.DigitalInOut(rst_pin)
    rst.direction = digitalio.Direction.OUTPUT

    # Reset the display
    rst.value = True
    time.sleep(0.01)
    rst.value = False
    time.sleep(0.01)
    rst.value = True
    time.sleep(0.12)

    def write_9bit(data, is_command):
        """Write 9 bits: DC bit + 8 data bits"""
        cs.value = False

        # First bit is DC (0 = command, 1 = data)
        mosi.value = not is_command
        sck.value = True
        sck.value = False

        # Then 8 data bits, MSB first
        for i in range(7, -1, -1):
            mosi.value = (data >> i) & 1
            sck.value = True
            sck.value = False

        cs.value = True

    # Parse and send the init sequence
    i = 0
    while i < len(init_seq):
        cmd = init_seq[i]
        if cmd == 0:
            break
        i += 1

        length = init_seq[i]
        i += 1

        has_delay = length & 0x80
        length = length & 0x7F

        # Send command
        write_9bit(cmd, True)

        # Send data bytes
        for j in range(length):
            write_9bit(init_seq[i], False)
            i += 1

        # Handle delay
        if has_delay:
            delay_ms = init_seq[i]
            i += 1
            time.sleep(delay_ms / 1000)

    # Cleanup
    cs.deinit()
    sck.deinit()
    mosi.deinit()
    rst.deinit()

# Send the initialization sequence to the display
print("Initializing ST7701S display...")
send_init_sequence(
    board.TFT_CS,
    board.TFT_SCK,
    board.TFT_MOSI,
    board.TFT_RST,
    init_sequence
)

# Create the dotclock framebuffer display
print("Creating framebuffer...")
fb = dotclockframebuffer.DotClockFramebuffer(
    **board.TFT_PINS,
    **board.TFT_TIMINGS,
)

# Create the display
display = framebufferio.FramebufferDisplay(fb, auto_refresh=True)

print(f"Display initialized: {display.width}x{display.height}")

# Simple test - fill with colors
import vectorio

# Create a simple colored rectangle
palette = displayio.Palette(1)
palette[0] = 0xFF0000  # Red

rect = vectorio.Rectangle(
    pixel_shader=palette,
    width=display.width,
    height=display.height // 3,
    x=0,
    y=0
)

palette2 = displayio.Palette(1)
palette2[0] = 0x00FF00  # Green

rect2 = vectorio.Rectangle(
    pixel_shader=palette2,
    width=display.width,
    height=display.height // 3,
    x=0,
    y=display.height // 3
)

palette3 = displayio.Palette(1)
palette3[0] = 0x0000FF  # Blue

rect3 = vectorio.Rectangle(
    pixel_shader=palette3,
    width=display.width,
    height=display.height // 3,
    x=0,
    y=2 * display.height // 3
)

# Create a group and add shapes
group = displayio.Group()
group.append(rect)
group.append(rect2)
group.append(rect3)

display.root_group = group

print("Display test complete - showing RGB stripes")

# Keep the program running
while True:
    time.sleep(1)
