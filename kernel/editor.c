#include "include/terminal.h"
#include "include/keyboard.h"
#include "include/filesystem.h"
#include "include/string.h"
#include "include/kmalloc.h"
#include "include/editor.h"
#include <stddef.h>

#define EDITOR_BUFFER_SIZE MAX_FILE_SIZE
#define EDITOR_MAX_ROWS (VGA_HEIGHT - 1)  // Lascia spazio per la barra di stato

static char buffer[EDITOR_BUFFER_SIZE];
static size_t buffer_len = 0;
static const char* current_file = NULL;
static size_t cursor_pos = 0;
static bool modified = false;

void editor_open(const char* path) {
    // Inizializza l'editor
    buffer_len = 0;
    cursor_pos = 0;
    modified = false;
    current_file = path;
    
    // Leggi il file se esiste
    size_t size;
    if (fs_read_file(path, (uint8_t*)buffer, &size)) {
        buffer_len = size;
        buffer[buffer_len] = '\0';
    }
    
    // Pulisci lo schermo e mostra il contenuto
    terminal_initialize();
    editor_render();
}

void editor_render(void) {
    terminal_initialize();
    
    // Stampa il contenuto
    for (size_t i = 0; i < buffer_len; i++) {
        terminal_putchar(buffer[i]);
    }
    
    // Stampa barra di stato
    terminal_row = VGA_HEIGHT - 1;
    terminal_column = 0;
    uint8_t old_color = terminal_color;
    terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_WHITE);
    
    char status[VGA_WIDTH + 1];
    size_t status_len = 0;
    const char* fname = current_file ? current_file : "[Nuovo File]";
    const char* mod = modified ? " [Modificato]" : "";
    
    // Fix signedness warnings by casting VGA_WIDTH
    size_t max_width = (size_t)VGA_WIDTH;
    
    for (size_t i = 0; fname[i] && status_len < max_width; i++)
        status[status_len++] = fname[i];
    for (size_t i = 0; mod[i] && status_len < max_width; i++)
        status[status_len++] = mod[i];
    while (status_len < max_width)
        status[status_len++] = ' ';
    
    for (size_t i = 0; i < max_width; i++) {
        terminal_putentryat(status[i], terminal_color, i, VGA_HEIGHT - 1);
    }
    
    terminal_color = old_color;
    
    // Ripristina il cursore alla posizione corretta
    size_t row = 0, col = 0;
    for (size_t i = 0; i < cursor_pos; i++) {
        if (buffer[i] == '\n') {
            row++;
            col = 0;
        } else {
            col++;
            if (col >= (size_t)VGA_WIDTH) {
                row++;
                col = 0;
            }
        }
    }
    terminal_row = row;
    terminal_column = col;
    update_cursor();
}

void editor_handle_input(char c) {
    if (c == CTRL_KEY('s')) {  // Ctrl+S: Salva
        if (current_file && fs_write_file(current_file, (uint8_t*)buffer, buffer_len)) {
            modified = false;
            // Mostra messaggio di conferma
            terminal_row = VGA_HEIGHT - 1;
            terminal_column = 0;
            uint8_t old_color = terminal_color;
            terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_GREEN);
            print("File salvato correttamente!");
            terminal_color = old_color;
        }
        return;
    }
    
    if (c == CTRL_KEY('q')) {  // Ctrl+Q: Esci
        if (modified) {
            // Chiedi conferma se ci sono modifiche non salvate
            terminal_row = VGA_HEIGHT - 1;
            terminal_column = 0;
            uint8_t old_color = terminal_color;
            terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_RED);
            print("File modificato. Premi Ctrl+Q di nuovo per uscire senza salvare, Ctrl+S per salvare");
            terminal_color = old_color;
            modified = false;  // Reset per richiedere un secondo Ctrl+Q
            return;
        }
        terminal_initialize();
        return;
    }
    
    if (buffer_len < EDITOR_BUFFER_SIZE - 1) {
        if (c == '\b' || c == 127) {  // Backspace
            if (cursor_pos > 0) {
                memmove(&buffer[cursor_pos - 1], &buffer[cursor_pos], buffer_len - cursor_pos);
                cursor_pos--;
                buffer_len--;
                modified = true;
            }
        } else if (c >= 32 && c < 127) {  // Caratteri stampabili
            memmove(&buffer[cursor_pos + 1], &buffer[cursor_pos], buffer_len - cursor_pos);
            buffer[cursor_pos] = c;
            cursor_pos++;
            buffer_len++;
            modified = true;
        }
    }
    
    editor_render();
}