#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @file keyboard.h
 * @brief Keyboard driver with multi-layout support for Vision OS
 * 
 * Provides keyboard input handling with support for multiple keyboard layouts
 * including US, Italian, French, German, and Spanish.
 */

// Macro for Ctrl key combination
#define CTRL_KEY(k) ((k) & 0x1f)

// Special key codes returned by keyboard_getchar
#define KEY_ARROW_UP    0x80
#define KEY_ARROW_DOWN  0x81
#define KEY_ARROW_LEFT  0x82
#define KEY_ARROW_RIGHT 0x83

/**
 * @brief Read a character from keyboard with current layout applied
 * @return ASCII character or special key code
 */
char keyboard_getchar(void);

/**
 * @brief Read raw PS/2 keyboard scancode
 * @return Raw scancode from keyboard controller
 */
uint8_t keyboard_read_scancode(void);

/**
 * @brief Supported keyboard layouts
 */
typedef enum {
    KB_LAYOUT_US = 0,   ///< US QWERTY layout
    KB_LAYOUT_IT = 1,   ///< Italian QWERTY layout
    KB_LAYOUT_FR = 2,   ///< French AZERTY layout
    KB_LAYOUT_DE = 3,   ///< German QWERTZ layout
    KB_LAYOUT_ES = 4,   ///< Spanish ISO layout
    KB_LAYOUT_COUNT     ///< Total number of supported layouts
} keyboard_layout_t;

/**
 * @brief Keyboard modifier key states
 */
typedef struct {
    bool shift_pressed;   ///< Shift key state
    bool ctrl_pressed;    ///< Control key state
    bool alt_pressed;     ///< Alt key state
    bool caps_lock;       ///< Caps Lock state
} key_modifiers_t;

/* Low-level I/O Functions */

/**
 * @brief Read byte from I/O port (x86 inb instruction)
 * @param port I/O port address
 * @return Byte read from port
 */
uint8_t inb(uint16_t port);

/**
 * @brief Write byte to I/O port (x86 outb instruction)
 * @param port I/O port address
 * @param val Byte to write
 */
void outb(uint16_t port, uint8_t val);

/* Keyboard Management API */

/**
 * @brief Read a key from keyboard (blocking)
 * @return Character code or key code
 */
char read_key(void);

/**
 * @brief Set active keyboard layout
 * @param layout Keyboard layout to activate
 * @return true if layout was valid, false otherwise
 */
bool keyboard_set_layout(keyboard_layout_t layout);

/**
 * @brief Get currently active keyboard layout
 * @return Current keyboard layout identifier
 */
keyboard_layout_t keyboard_get_current_layout(void);

/**
 * @brief Get human-readable name of keyboard layout
 * @param layout Keyboard layout identifier
 * @return Pointer to layout name string
 */
const char* keyboard_get_layout_name(keyboard_layout_t layout);

/**
 * @brief Convert PS/2 scancode to ASCII using current layout
 * @param scancode PS/2 scancode
 * @return ASCII character or special key code
 */
char scancode_to_ascii(uint8_t scancode);

#endif // KEYBOARD_H
