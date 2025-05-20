#include "include/terminal.h"
#include "include/utf8.h"

// VGA text mode buffer e costanti
volatile uint16_t* vga_buffer = (volatile uint16_t*)0xB8000;
const int VGA_WIDTH = 80;
const int VGA_HEIGHT = 25;

// Posizione corrente del cursore
size_t terminal_row;
size_t terminal_column;
uint8_t terminal_color;

// Funzioni per la gestione del terminale
uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}

uint16_t vga_entry(unsigned char c, uint8_t color) {
    return (uint16_t) c | (uint16_t) color << 8;
}

// Inizializza il terminale
void terminal_initialize(void) {
    terminal_row = 0;
    terminal_column = 0;
    terminal_color = vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    for (size_t y = 0; y < (size_t)VGA_HEIGHT; y++) {
        for (size_t x = 0; x < (size_t)VGA_WIDTH; x++) {
            const size_t index = y * (size_t)VGA_WIDTH + x;
            vga_buffer[index] = vga_entry(' ', terminal_color);
        }
    }
}

// Imposta il colore del terminale
void terminal_set_color(uint8_t color) {
    terminal_color = color;
}

// Scrive un carattere in una posizione specifica
void terminal_putentryat(char c, uint8_t color, size_t x, size_t y) {
    const size_t index = y * (size_t)VGA_WIDTH + x;
    vga_buffer[index] = vga_entry(c, color);
}

// Gestisce il ritorno a capo
void terminal_newline(void) {
    terminal_column = 0;
    if (++terminal_row == (size_t)VGA_HEIGHT) {
        // Scroll del terminale
        for (size_t y = 0; y < (size_t)VGA_HEIGHT - 1; y++) {
            for (size_t x = 0; x < (size_t)VGA_WIDTH; x++) {
                const size_t src_index = (y + 1) * (size_t)VGA_WIDTH + x;
                const size_t dst_index = y * (size_t)VGA_WIDTH + x;
                vga_buffer[dst_index] = vga_buffer[src_index];
            }
        }
        
        // Pulisci l'ultima riga
        for (size_t x = 0; x < (size_t)VGA_WIDTH; x++) {
            const size_t index = ((size_t)VGA_HEIGHT - 1) * (size_t)VGA_WIDTH + x;
            vga_buffer[index] = vga_entry(' ', terminal_color);
        }
        terminal_row = (size_t)VGA_HEIGHT - 1;
    }
}

// Scrive un carattere
void terminal_putchar(char c) {
    if (c == '\n') {
        terminal_newline();
    } else {
        terminal_putentryat(c, terminal_color, terminal_column, terminal_row);
        if (terminal_column + 1 >= (size_t)VGA_WIDTH) {
            terminal_newline();
        } else {
            terminal_column++;
        }
    }
}

// Stampa una stringa
void print(const char* str) {
    for (size_t i = 0; str[i] != '\0';) {
        terminal_putchar_utf8(str, &i);
    }
}
