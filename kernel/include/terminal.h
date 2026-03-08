#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdint.h>
#include <stddef.h>

/**
 * @file terminal.h
 * @brief VGA text mode terminal driver for Vision OS
 * 
 * Provides low-level VGA text mode output, cursor control,
 * and terminal manipulation functions for displaying text on x86 systems.
 */

// VGA terminal constants
extern const int VGA_WIDTH;    ///< Terminal width in characters (80)
extern const int VGA_HEIGHT;   ///< Terminal height in characters (25)
extern volatile uint16_t* vga_buffer;  ///< VGA buffer memory address (0xB8000)

// Current cursor position
extern size_t terminal_row;     ///< Current row position
extern size_t terminal_column;  ///< Current column position
extern uint8_t terminal_color;  ///< Current text color attribute

/**
 * @brief VGA color palette enumeration
 * Defines 16 standard VGA colors (8 normal + 8 bright)
 */
enum vga_color {
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_BLUE = 1,
    VGA_COLOR_GREEN = 2,
    VGA_COLOR_CYAN = 3,
    VGA_COLOR_RED = 4,
    VGA_COLOR_MAGENTA = 5,
    VGA_COLOR_BROWN = 6,
    VGA_COLOR_LIGHT_GREY = 7,
    VGA_COLOR_DARK_GREY = 8,
    VGA_COLOR_LIGHT_BLUE = 9,
    VGA_COLOR_LIGHT_GREEN = 10,
    VGA_COLOR_LIGHT_CYAN = 11,
    VGA_COLOR_LIGHT_RED = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_LIGHT_BROWN = 14,
    VGA_COLOR_WHITE = 15,
    VGA_COLOR_YELLOW = 14
};

/* Terminal API Functions */

/**
 * @brief Combine foreground and background colors into a color attribute byte
 * @param fg Foreground color
 * @param bg Background color
 * @return Color attribute byte
 */
uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg);

/**
 * @brief Create a VGA entry (character + color)
 * @param c Character to display
 * @param color Color attribute byte
 * @return Complete VGA entry (16-bit)
 */
uint16_t vga_entry(unsigned char c, uint8_t color);

/**
 * @brief Initialize terminal: clear screen, reset cursor
 */
void terminal_initialize(void);

/**
 * @brief Set the current text color for subsequent output
 * @param color Color attribute byte
 */
void terminal_set_color(uint8_t color);

/**
 * @brief Write a character at specific position
 * @param c Character to write
 * @param color Color for this character
 * @param x Column position (0-79)
 * @param y Row position (0-24)
 */
void terminal_putentryat(char c, uint8_t color, size_t x, size_t y);

/**
 * @brief Handle newline and scrolling
 */
void terminal_newline(void);

/**
 * @brief Output a single character (handles newlines, backspace)
 * @param c Character to output
 */
void terminal_putchar(char c);

/**
 * @brief Print a null-terminated string
 * @param str String to print
 */
void print(const char* str);

/**
 * @brief Update hardware cursor position
 */
void update_cursor(void);

#endif // TERMINAL_H
