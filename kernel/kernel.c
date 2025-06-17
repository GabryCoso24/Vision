#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Include headers dei moduli
#include "include/keyboard.h"
#include "include/terminal.h"
#include "include/string.h"
#include "include/utf8.h"
#include "include/commands.h"
#include "include/filesystem.h"
#include "include/kmalloc.h"

// Definizioni per intestazione Multiboot (Multiboot 1 standard)
#define MULTIBOOT_MAGIC 0x1BADB002
#define MULTIBOOT_FLAGS 0x00000003  // Allinea moduli a 4KB e fornisci info di memoria
#define MULTIBOOT_CHECKSUM -(MULTIBOOT_MAGIC + MULTIBOOT_FLAGS)

// Sezione multiboot per l'intestazione
__attribute__((section(".multiboot")))
const uint32_t multiboot_header[] = {
    MULTIBOOT_MAGIC,
    MULTIBOOT_FLAGS,
    MULTIBOOT_CHECKSUM
};

// Modalità terronia
bool terronia_mode = false;

void kernel_main() {
    // Inizializza il terminale
    terminal_initialize();

    kmem_init(); // Inizializza il gestore di memoria

    fs_init(); // Inizializza il filesystem

    // Imposta il layout predefinito della tastiera (US)
    keyboard_set_layout(KB_LAYOUT_IT);
    
    // Messaggio di benvenuto
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("=================================\n");
    print("      Vision OS v");
    print(VISION_VERSION);
    print("        \n");
    print("=================================\n\n");
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print("Sistema avviato correttamente!\n");
    print("Layout tastiera corrente: ");
    print(keyboard_get_layout_name(keyboard_get_current_layout()));
    print("\nDigita 'help' per vedere i comandi disponibili.\n> ");
    
    // Semplice shell di input
    char buffer[80] = {0};
    int index = 0;
    
    while (1) {
        char c = read_key();
        
        if (c == '\n') {
            print("\n");
            buffer[index] = '\0';
            
            // Esegui il comando inserito
            execute_command(buffer);
            
            // Prepara per il prossimo comando
            print("> ");
            index = 0;
        } else if (c == '\b' && index > 0) {
            // Gestisci backspace
            index--;
            terminal_column--;
            terminal_putentryat(' ', terminal_color, terminal_column, terminal_row);
			update_cursor();
        } else if (index < 79 && c >= 32 && c <= 126) {
            buffer[index++] = c;
            terminal_putchar(c);
        }
    }
}

// Entry point Multiboot2
void _start() {
    kernel_main();
}
