#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>

// Define CTRL_KEY macro
#define CTRL_KEY(k) ((k) & 0x1f)

char keyboard_getchar(void);
uint8_t keyboard_read_scancode(void);


// Identificatori dei layout di tastiera supportati
typedef enum {
    KB_LAYOUT_US = 0,
    KB_LAYOUT_IT = 1,
    KB_LAYOUT_FR = 2,
    KB_LAYOUT_DE = 3,
    KB_LAYOUT_ES = 4,
    KB_LAYOUT_COUNT // Numero totale di layout supportati
} keyboard_layout_t;

// Struttura per gestire i tasti modificatori
typedef struct {
    bool shift_pressed;
    bool ctrl_pressed;
    bool alt_pressed;
    bool caps_lock;
} key_modifiers_t;

// Funzioni di I/O di basso livello
uint8_t inb(uint16_t port);
void outb(uint16_t port, uint8_t val);

// Funzioni per la gestione della tastiera
char read_key(void);
bool keyboard_set_layout(keyboard_layout_t layout);
keyboard_layout_t keyboard_get_current_layout(void);
const char* keyboard_get_layout_name(keyboard_layout_t layout);

// Funzione per convertire scancode in carattere usando il layout attuale
char scancode_to_ascii(uint8_t scancode);

#endif // KEYBOARD_H
