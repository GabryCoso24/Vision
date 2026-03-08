/**
 * @file terminal.c
 * @brief VGA Text Mode Terminal Driver Implementation
 * 
 * Provides low-level VGA text mode output for Vision OS. Implements
 * cursor control, scrolling, and color support for 80x25 text display.
 */

#include "include/terminal.h"
#include "include/utf8.h"
#include "include/keyboard.h"

// VGA text mode buffer and constants
volatile uint16_t* vga_buffer = (volatile uint16_t*)0xB8000;  ///< VGA video memory
const int VGA_WIDTH = 80;   ///< Terminal width in characters
const int VGA_HEIGHT = 25;  ///< Terminal height in characters

// Current cursor position and color
size_t terminal_row;
size_t terminal_column;
uint8_t terminal_color;

/**
 * @brief Update VGA hardware cursor position
 * Writes new cursor position to VGA controller ports
 */
void update_cursor(void) {
    uint16_t pos = terminal_row * VGA_WIDTH + terminal_column;
    
    // VGA controller command and control ports
    outb(0x3D4, 14);                  // Write cursor high byte register (0x0E)
    outb(0x3D5, (uint8_t)(pos >> 8)); // Send high byte of cursor position
    outb(0x3D4, 15);                  // Write cursor low byte register (0x0F)
    outb(0x3D5, (uint8_t)pos);        // Send low byte of cursor position
}

/**
 * @brief Initialize VGA cursor hardware
 * Sets cursor size and appearance
 */
void init_cursor(void) {
    // Set cursor start line (0-15, where 15 is bottom)
    outb(0x3D4, 0x0A);
    outb(0x3D5, (inb(0x3D5) & 0xC0) | 14); // Start at line 14
    
    // Set cursor end line (0-15)
    outb(0x3D4, 0x0B);
    outb(0x3D5, (inb(0x3D5) & 0xE0) | 15); // End at line 15
    
    // Update cursor to initial position
    update_cursor();
}

/**
 * @brief Combine foreground and background colors into VGA attribute byte
 * @param fg Foreground color (0-15)
 * @param bg Background color (0-7)
 * @return Color attribute byte suitable for VGA entry
 */
uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}

/**
 * @brief Create a complete VGA entry (character + color attribute)
 * @param c Character code to display
 * @param color Color attribute byte
 * @return 16-bit VGA entry ready for video memory
 */
uint16_t vga_entry(unsigned char c, uint8_t color) {
    return (uint16_t) c | (uint16_t) color << 8;
}

/**
 * @brief Initialize terminal
 * Clears screen, resets cursor, and sets up VGA hardware
 */
void terminal_initialize(void) {
    terminal_row = 0;
    terminal_column = 0;
    terminal_color = vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    
    // Clear entire screen with spaces
    for (size_t y = 0; y < (size_t)VGA_HEIGHT; y++) {
        for (size_t x = 0; x < (size_t)VGA_WIDTH; x++) {
            const size_t index = y * (size_t)VGA_WIDTH + x;
            vga_buffer[index] = vga_entry(' ', terminal_color);
        }
    }
    
    // Initialize hardware cursor
    init_cursor();
}

/**
 * @brief Set the default color for subsequent terminal output
 * @param color Color attribute byte from vga_entry_color()
 */
void terminal_set_color(uint8_t color) {
    terminal_color = color;
}

/**
 * @brief Write a character at specific screen coordinates
 * Direct write to VGA memory without checking bounds
 * 
 * @param c Character to display
 * @param color Color attribute for this character
 * @param x Column (0-79)
 * @param y Row (0-24)
 */
void terminal_putentryat(char c, uint8_t color, size_t x, size_t y) {
    const size_t index = y * (size_t)VGA_WIDTH + x;
    vga_buffer[index] = vga_entry(c, color);
}

/**
 * @brief Handle newline and implement scrolling
 * Moves cursor to next line, scrolls screen up if needed
 */
void terminal_newline(void) {
    terminal_column = 0;
    if (++terminal_row == (size_t)VGA_HEIGHT) {
        // Screen full - scroll up by copying rows
        for (size_t y = 0; y < (size_t)VGA_HEIGHT - 1; y++) {
            for (size_t x = 0; x < (size_t)VGA_WIDTH; x++) {
                const size_t src_index = (y + 1) * (size_t)VGA_WIDTH + x;
                const size_t dst_index = y * (size_t)VGA_WIDTH + x;
                vga_buffer[dst_index] = vga_buffer[src_index];
            }
        }
        
        // Clear bottom line
        for (size_t x = 0; x < (size_t)VGA_WIDTH; x++) {
            const size_t index = ((size_t)VGA_HEIGHT - 1) * (size_t)VGA_WIDTH + x;
            vga_buffer[index] = vga_entry(' ', terminal_color);
        }
        terminal_row = (size_t)VGA_HEIGHT - 1;
    }
    update_cursor();
}

/**
 * @brief Output a single character with special handling
 * Handles newlines, backspace, and regular characters
 * 
 * @param c Character to output (or control code)
 */
void terminal_putchar(char c) {
    if (c == '\n') {
        // Newline - move to next line
        terminal_newline();
    } 
    else if (c == '\b' || c == 127) {
        // Backspace or DEL character - delete previous character
        if (terminal_column > 0) {
            terminal_column--;
            terminal_putentryat(' ', terminal_color, terminal_column, terminal_row);
            update_cursor();
        } 
        else if (terminal_row > 0) {
            // Move to previous line if at start of current line
            terminal_row--;
            terminal_column = (size_t)VGA_WIDTH - 1;
            terminal_putentryat(' ', terminal_color, terminal_column, terminal_row);
            update_cursor();
        }
    }
    else {
        // Regular character - display it
        terminal_putentryat(c, terminal_color, terminal_column, terminal_row);
        if (terminal_column + 1 >= (size_t)VGA_WIDTH) {
            // Wrap to next line
            terminal_newline();
        } else {
            terminal_column++;
            update_cursor();
        }
    }
}

/**
 * @brief Print null-terminated string to terminal
 * Handles UTF-8 encoded characters
 * 
 * @param str Null-terminated string to print
 */
void print(const char* str) {
    for (size_t i = 0; str[i] != '\0';) {
        terminal_putchar_utf8(str, &i);
    }
}
