/**
 * @file keyboard.c
 * @brief PS/2 Keyboard Driver with Multi-Layout Support
 * 
 * Implements PS/2 keyboard input handling for Vision OS with support
 * for multiple international keyboard layouts (US, Italian, French, German, Spanish).
 * Includes scancode translation, modifier key handling, and UTF-8 support.
 */

#include "include/keyboard.h"
#include "include/terminal.h"
#include "include/string.h"
#include "include/utf8.h"

// PS/2 keyboard port definitions
#define KEYBOARD_DATA_PORT 0x60     ///< Data port for keyboard input
#define KEYBOARD_STATUS_PORT 0x64   ///< Status port for keyboard controller

// Key codes for modifier keys
#define LCTRL   0x1D    ///< Left Control scancode
#define RCTRL   0x1D    ///< Right Control scancode

// Current active keyboard layout
static keyboard_layout_t current_layout = KB_LAYOUT_IT;
static bool altgr_pressed = false;

static char scancode_to_altgr_ascii(uint8_t scancode) {
    if (current_layout == KB_LAYOUT_IT) {
        switch (scancode) {
            case 0x27: return '@';  // AltGr + ò
            case 0x1A: return '[';  // AltGr + è
            case 0x1B: return ']';  // AltGr + +
            case 0x0C: return '{';  // AltGr + ì
            case 0x0D: return '}';  // AltGr + ^
            case 0x2B: return '#';  // AltGr + ù
            case 0x29: return '\\'; // AltGr + backslash key
            case 0x35: return '|';  // AltGr + -
            default: return 0;
        }
    }

    return 0;
}

/**
 * @brief UTF-8 codepoint mapping entry
 * Maps PS/2 scancodes to Unicode codepoints for special characters
 */
typedef struct {
    uint8_t scancode;       ///< PS/2 scancode
    uint32_t codepoint;     ///< Unicode codepoint
} utf8_mapping_t;

// UTF-8 mappings for Italian keyboard layout
static const utf8_mapping_t it_utf8_mappings[] = {
    {0x27, 0x00F2},  // ò (o with grave) - scancode 0x27
    {0x28, 0x00E0},  // à (a with grave) - scancode 0x28
    {0x1A, 0x00E8},  // è (e with grave) - scancode 0x1A
    {0x1B, 0x002B},  // + plus sign - scancode 0x1B
    {0x2B, 0x00F9},  // ù (u with grave) - scancode 0x2B
    {0x0C, 0x00EC},  // ì (i with grave) - scancode 0x0C
    {0x00, 0x00}     // End of table
};

// UTF-8 mappings for French keyboard layout
static const utf8_mapping_t fr_utf8_mappings[] = {
    {0x28, 0x00E7},  // ç (c cedilla)
    {0x1A, 0x00E9},  // é (e with acute)
    {0x1B, 0x00E8},  // è (e with grave)
    {0x2B, 0x00E0},  // à (a with grave)
    {0x0C, 0x00F9},  // ù (u with grave)
    {0x00, 0x00}     // End of table
};

// UTF-8 mappings for German keyboard layout
static const utf8_mapping_t de_utf8_mappings[] = {
    {0x27, 0x00E4},  // ä (a umlaut)
    {0x28, 0x00F6},  // ö (o umlaut)
    {0x1A, 0x00FC},  // ü (u umlaut)
    {0x2B, 0x00DF},  // ß (eszett)
    {0x00, 0x00}     // End of table
};

// UTF-8 mappings for Spanish keyboard layout
static const utf8_mapping_t es_utf8_mappings[] = {
    {0x28, 0x00F1},  // ñ (n tilde)
    {0x1A, 0x00E9},  // é (e with acute)
    {0x1B, 0x00ED},  // í (i with acute)
    {0x2B, 0x00F3},  // ó (o with acute)
    {0x0C, 0x00FA},  // ú (u with acute)
    {0x00, 0x00}     // End of table
};

// Keyboard modifier states
static key_modifiers_t modifiers = {false, false, false, false};

// Layout name lookup table
static const char* layout_names[KB_LAYOUT_COUNT] = {
    "us",  // US - English United States
    "it",  // IT - Italian
    "fr",  // FR - French
    "de",  // DE - German
    "es"   // ES - Spanish
};

// US QWERTY layout - normal keys
static const char us_layout_normal[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout US con SHIFT
static const char us_layout_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|',
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout IT senza modificatori - CORRETTO
static const char it_layout_normal[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '\'', 0, '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', 0, 0, '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 0, 0, '\\', 0, 0,
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '-', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout IT con SHIFT - CORRETTO 
static const char it_layout_shift[128] = {
    0, 27, '!', '"', 0xA3, '$', '%', '&', '/', '(', ')', '=', '?', '^', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', 0, '*', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 0, 0, '|', 0, 0,
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', ';', ':', '_', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout di tastiera francese (AZERTY)
static const char fr_layout_normal[128] = {
    0, 27, '&', 'e', '"', '\'', '(', '-', 'e', '_', 'c', 'a', ')', '=', '\b', '\t',
    'a', 'z', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '^', '$', '\n', 0,
    'q', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'm', 'u', '*', 0, '<',
    'w', 'x', 'c', 'v', 'b', 'n', ',', ';', ':', '!', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout francese con SHIFT
static const char fr_layout_shift[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '@', '+', '\b', '\t',
    'A', 'Z', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '"', '#', '\n', 0,
    'Q', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'M', '%', '~', 0, '>',
    'W', 'X', 'C', 'V', 'B', 'N', '?', '.', '/', '|', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout di tastiera tedesca (QWERTZ)
static const char de_layout_normal[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 's', '\'', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'z', 'u', 'i', 'o', 'p', 'u', '+', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'o', 'a', '#', 0, '<',
    'y', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '-', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout tedesco con SHIFT
static const char de_layout_shift[128] = {
    0, 27, '!', '"', '#', '$', '%', '&', '/', '(', ')', '=', '?', '`', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Z', 'U', 'I', 'O', 'P', 'U', '*', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'O', 'A', '\'', 0, '>',
    'Y', 'X', 'C', 'V', 'B', 'N', 'M', ';', ':', '_', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout di tastiera spagnola (QWERTY)
static const char es_layout_normal[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '\'', '!', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '`', '+', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'n', '\'', '@', 0, '<',
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '-', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout spagnolo con SHIFT
static const char es_layout_shift[128] = {
    0, 27, '!', '"', '#', '$', '%', '&', '/', '(', ')', '=', '?', '?', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '^', '*', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'N', '"', '@', 0, '>',
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', ';', ':', '_', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};


/**
 * @brief Set active keyboard layout
 * Changes which keyboard layout is used for scancode translation
 * 
 * @param layout Keyboard layout to activate
 * @return true if layout is valid, false otherwise
 */
bool keyboard_set_layout(keyboard_layout_t layout) {
    if (layout >= KB_LAYOUT_COUNT)
        return false;
    
    current_layout = layout;
    return true;
}

/**
 * @brief Get current active keyboard layout
 * @return Currently active layout identifier
 */
keyboard_layout_t keyboard_get_current_layout(void) {
    return current_layout;
}

/**
 * @brief Get human-readable name of keyboard layout
 * @param layout Keyboard layout identifier
 * @return Pointer to layout name string (e.g., "us", "it", "fr")
 */
const char* keyboard_get_layout_name(keyboard_layout_t layout) {
    if (layout >= KB_LAYOUT_COUNT)
        return "unknown";
    
    return layout_names[layout];
}

/**
 * @brief Read byte from I/O port (x86 inb instruction)
 * Low-level port I/O for keyboard controller access
 * 
 * @param port I/O port address to read from
 * @return Byte value read from port
 */
uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/**
 * @brief Write byte to I/O port (x86 outb instruction)
 * Low-level port I/O for keyboard controller control
 * 
 * @param port I/O port address to write to
 * @param val Byte value to write to port
 */
void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

/**
 * @brief Get UTF-8 codepoint for scancode
 * Maps special characters (accented, umlauts, etc) to Unicode codepoints
 * 
 * @param scancode PS/2 scancode to lookup
 * @return Unicode codepoint or 0 if not a special character
 */
uint32_t get_utf8_codepoint(uint8_t scancode) {
    const utf8_mapping_t* mappings = NULL;
    
    // Select mapping table based on current layout
    switch (current_layout) {
        case KB_LAYOUT_IT:
        mappings = it_utf8_mappings;
        break;
        case KB_LAYOUT_FR:
        mappings = fr_utf8_mappings;
        break;
        case KB_LAYOUT_DE:
        mappings = de_utf8_mappings;
        break;
        case KB_LAYOUT_ES:
        mappings = es_utf8_mappings;
        break;
        default:
        return 0;  // Nessuna mappatura UTF-8 speciale per layout US
    }
    
    // Cerca lo scancode nella tabella di mappatura
    if (mappings != NULL) {
        for (int i = 0; mappings[i].codepoint != 0; i++) {
            if (mappings[i].scancode == scancode) {
                return mappings[i].codepoint;
            }
        }
    }
    
    return 0;  // Nessuna mappatura trovata
}


/**
 * @brief Handle special key combinations and modifier keys
 * Processes Shift, Ctrl, Alt, Caps Lock, and Ctrl+Alt+L layout switching
 * 
 * @param scancode PS/2 key scancode
 * @param is_keydown true if key is pressed, false if released
 */
void handle_special_keys(uint8_t scancode, bool is_keydown) {
    switch (scancode) {
        case 0x2A:  // LEFT_SHIFT
        case 0x36:  // RIGHT_SHIFT
            modifiers.shift_pressed = is_keydown;
            break;
        case 0x1D:  // CTRL
            modifiers.ctrl_pressed = is_keydown;
            break;
        case 0x38:  // ALT
            modifiers.alt_pressed = is_keydown;
            break;
        case 0x3A:  // CAPS_LOCK
            if (is_keydown) {
                // Toggle caps lock on key press, not release
                modifiers.caps_lock = !modifiers.caps_lock;
            }
            break;
        case 0x26:  // L key (for Ctrl+Alt+L layout cycling)
            if (is_keydown && modifiers.ctrl_pressed && modifiers.alt_pressed) {
                // Cycle to next layout
                keyboard_layout_t next_layout = (current_layout + 1) % KB_LAYOUT_COUNT;
                keyboard_set_layout(next_layout);
                
                // Display layout change notification
                terminal_putchar('\n');
                print("Keyboard layout changed to: ");
                print(keyboard_get_layout_name(next_layout));
                terminal_putchar('\n');
                print("> ");
            }
            break;
    }
}

/**
 * @brief Convert PS/2 scancode to ASCII using current layout
 * Handles shift, caps lock, and multi-layout support
 * 
 * @param scancode PS/2 key scancode
 * @return ASCII character or 0 if not a printable character
 */
char scancode_to_ascii(uint8_t scancode) {
    // Verify valid scancode range
    if (scancode >= 128)
        return 0;

    // AltGr combinations take precedence for symbols
    if (altgr_pressed) {
        char altgr_char = scancode_to_altgr_ascii(scancode);
        if (altgr_char != 0) {
            return altgr_char;
        }
    }
    
    // Determine if using shifted layout
    bool use_shift = modifiers.shift_pressed ^ modifiers.caps_lock;
    
    // Select appropriate layout table
    const char* layout;
    switch (current_layout) {
        case KB_LAYOUT_US:
            layout = use_shift ? us_layout_shift : us_layout_normal;
            break;
        case KB_LAYOUT_IT:
            layout = use_shift ? it_layout_shift : it_layout_normal;
            break;
        case KB_LAYOUT_FR:
            layout = use_shift ? fr_layout_shift : fr_layout_normal;
            break;
        case KB_LAYOUT_DE:
            layout = use_shift ? de_layout_shift : de_layout_normal;
            break;
        case KB_LAYOUT_ES:
            layout = use_shift ? es_layout_shift : es_layout_normal;
            break;
        default:
            layout = use_shift ? us_layout_shift : us_layout_normal;
    }
    
    // Get character from layout table
    char c = layout[scancode];
    
    // If layout returns 0, check for UTF-8 special characters
    if (c == 0) {
        uint32_t codepoint = get_utf8_codepoint(scancode);
        if (codepoint != 0) {
            // Convert Unicode codepoint to Code Page 437 character
            c = map_unicode_to_ascii(codepoint);
        }
    }
    
    return c;
}

/**
 * @brief Read a key from keyboard (blocking)
 * Waits for PS/2 keyboard input and returns converted ASCII character
 * 
 * @return ASCII character from keyboard
 */
char read_key(void) {
    uint8_t scancode;
    char c;
    
    do {
        // Check if keyboard buffer has data
        if ((inb(0x64) & 1) == 0) {
            // No data - wait briefly
            __asm__ volatile ("pause");
            continue;
        }
        
        // Read scancode from keyboard
        scancode = inb(0x60);
        
        // Handle extended scancodes (E0 prefix for arrow keys, etc.)
        if (scancode == 0xE0) {
            // Wait for next byte
            while ((inb(0x64) & 1) == 0) {
                __asm__ volatile ("pause");
            }
            uint8_t extended = inb(0x60);
            
            // Only process key presses (not releases)
            if (!(extended & 0x80)) {
                uint8_t clean_extended = extended & 0x7F;
                switch (clean_extended) {
                    case 0x48: return KEY_ARROW_UP;
                    case 0x50: return KEY_ARROW_DOWN;
                    case 0x4B: return KEY_ARROW_LEFT;
                    case 0x4D: return KEY_ARROW_RIGHT;
                    default: continue;
                }
            }
            continue;
        }
        
        // Determine if key is pressed (bit 7 inactive) or released
        bool is_keydown = !(scancode & 0x80);
        uint8_t clean_scancode = scancode & 0x7F;
        
        // Handle modifier keys
        handle_special_keys(clean_scancode, is_keydown);
        
        // Skip key releases - only process key presses
        if (!is_keydown)
            continue;
        
        // Convert scan code to ASCII/character
        c = scancode_to_ascii(clean_scancode);
        
        // Return if valid printable character
        if (c != 0) {
            // Handle Ctrl+ combinations for editor shortcuts
            if (modifiers.ctrl_pressed && c >= 'a' && c <= 'z') {
                return CTRL_KEY(c);
            }
            if (modifiers.ctrl_pressed && c >= 'A' && c <= 'Z') {
                return CTRL_KEY((char)(c - 'A' + 'a'));
            }
            return c;
        }
            
    } while (1);  // Loop until printable character received
}

uint8_t keyboard_read_scancode(void) {
    while (!(inb(KEYBOARD_STATUS_PORT) & 1));
    return inb(KEYBOARD_DATA_PORT);
}

char keyboard_getchar(void) {
    while (1) {
        uint8_t scancode = keyboard_read_scancode();

        // Determine if key is pressed or released
        bool is_keydown = !(scancode & 0x80);
        uint8_t clean_scancode = scancode & 0x7F;

        // Keep modifier state updated (Shift/Ctrl/Alt/Caps)
        handle_special_keys(clean_scancode, is_keydown);

        // Ignore key releases for character generation
        if (!is_keydown) {
            continue;
        }

        char c = scancode_to_ascii(clean_scancode);
        if (c == 0) {
            continue;
        }

        // Convert Ctrl+letter to control character for editor shortcuts
        if (modifiers.ctrl_pressed && c >= 'a' && c <= 'z') {
            return CTRL_KEY(c);
        }
        if (modifiers.ctrl_pressed && c >= 'A' && c <= 'Z') {
            return CTRL_KEY((char)(c - 'A' + 'a'));
        }

        return c;
    }
}