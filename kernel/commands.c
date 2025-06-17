#include "include/commands.h"
#include "include/terminal.h"
#include "include/keyboard.h"
#include "include/string.h"
#include "include/filesystem.h"
#include "include/editor.h"

// Definizione versione del sistema
const char* VISION_VERSION = "0.1.0";

// Variabile esterna per la modalità terronia (definita in kernel.c)
extern bool terronia_mode;

// Stampa i layout disponibili
void print_available_layouts(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("Layout di tastiera disponibili:\n");
    
    for (int i = 0; i < KB_LAYOUT_COUNT; i++) {
        print(" - ");
        print(keyboard_get_layout_name(i));
        print("\n");
    }
    
    print("\nUsa il comando 'layout NOME' per cambiare layout.\n");
    print("Oppure premi Ctrl+Alt+L per cambiare ciclicamente.\n");
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

// Funzione per mostrare l'aiuto
void show_help(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("Comandi disponibili:\n");
    print(" - help     : mostra questo messaggio\n");
    print(" - clear    : pulisce lo schermo\n");
    print(" - version  : mostra la versione del sistema\n");
    print(" - layout   : mostra o imposta il layout della tastiera\n");
    print(" - terronia : attiva/disattiva la modalità terronia\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

// Funzione per pulire lo schermo
void clear_screen(void) {
    terminal_initialize();
}

// Funzione per mostrare la versione
void show_version(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_MAGENTA, VGA_COLOR_BLACK));
    print("Vision OS versione ");
    print(VISION_VERSION);
    print("\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

// Funzione per gestire il comando layout
void handle_layout_command(const char* args) {
    if (args == NULL || *args == '\0') {
        // Mostra il layout attuale
        print("Layout tastiera attuale: ");
        print(keyboard_get_layout_name(keyboard_get_current_layout()));
        print("\n");
        print_available_layouts();
        return;
    }
    
    // Cerca il layout richiesto
    keyboard_layout_t selected_layout = KB_LAYOUT_COUNT; // Valore non valido
    
    for (int i = 0; i < KB_LAYOUT_COUNT; i++) {
        if (strcmp(args, keyboard_get_layout_name(i)) == 0) {
            selected_layout = i;
            break;
        }
    }
    
    if (selected_layout < KB_LAYOUT_COUNT) {
        // Layout trovato, impostalo
        keyboard_set_layout(selected_layout);
        print("Layout tastiera impostato a: ");
        print(keyboard_get_layout_name(selected_layout));
        print("\n");
    } else {
        // Layout non trovato
        terminal_set_color(vga_entry_color(VGA_COLOR_RED, VGA_COLOR_BLACK));
        print("Layout non valido: ");
        print(args);
        print("\n");
        print_available_layouts();
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    }
}

// Funzione per gestire la modalità terronia
void toggle_terronia(void) {
    terronia_mode = !terronia_mode;
    
    if (terronia_mode) {
        terminal_set_color(vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK));
        print("Modalità terronia attivata! Uè uè!\n");
        keyboard_set_layout(KB_LAYOUT_IT);
        print("Layout tastiera impostato automaticamente a: ");
        print(keyboard_get_layout_name(keyboard_get_current_layout()));
        print("\n");
    } else {
        terminal_set_color(vga_entry_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK));
        print("Modalità terronia disattivata.\n");
    }
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

// Esegue un comando
void execute_command(const char* command) {
    if (strcmp(command, "") == 0) {
        // Comando vuoto, non fare nulla
        return;
    }
    
    // Parsing del comando e degli argomenti
    char cmd[80] = {0};
    const char* args = NULL;
    
    int i = 0;
    while (command[i] && command[i] != ' ' && i < 79) {
        cmd[i] = command[i];
        i++;
    }
    cmd[i] = '\0';
    
    if (command[i] == ' ') {
        args = &command[i + 1];
    }
    
    // Esegui il comando appropriato
    if (strcmp(cmd, "help") == 0) {
        show_help();
    } else if (strcmp(cmd, "clear") == 0) {
        clear_screen();
    } else if (strcmp(cmd, "version") == 0) {
        show_version();
    } else if (strcmp(cmd, "layout") == 0) {
        handle_layout_command(args);
    } else if (strcmp(cmd, "terronia") == 0) {
        toggle_terronia();
    } else if (strcmp(cmd, "ls") == 0) {
        fs_list_directory(args);
    } else if (strcmp(cmd, "cd") == 0) {
        if (!args) {
            print("Specificare una directory\n");
            return;
        }
        if (!fs_change_directory(args)) {
            print("Directory non trovata: ");
            print(args);
            print("\n");
        }
    } else if (strcmp(cmd, "pwd") == 0) {
        print(fs_get_current_path());
        print("\n");
    } else if (strcmp(cmd, "mkdir") == 0) {
        if (!args) {
            print("Specificare un nome per la directory\n");
            return;
        }
        if (!fs_create_file(args, true)) {
            print("Impossibile creare la directory\n");
        }
    } else if (strcmp(cmd, "touch") == 0) {
        if (!args) {
            print("Specificare un nome per il file\n");
            return;
        }
        if (!fs_create_file(args, false)) {
            print("Impossibile creare il file\n");
        }
    } else if (strcmp(cmd, "edit") == 0) {
        if (!args) {
            print("Specificare un nome file\n");
            return;
        }
        editor_open(args);
        
        char c;
        bool quit = false;
        while (!quit) {
            c = keyboard_getchar();
            if (c == CTRL_KEY('q')) {
                editor_handle_input(c);  // Lascia che l'editor gestisca l'uscita
                // Assume editor_handle_input handles quitting; exit loop after 'q'
                quit = true;
            } else if (c) {
                editor_handle_input(c);
            }
        }
    } else if (strcmp(cmd, "cat") == 0) {
        if (!args) {
            print("Specificare un nome file\n");
            return;
        }
        uint8_t buffer[MAX_FILE_SIZE];
        size_t size;
        if (fs_read_file(args, buffer, &size)) {
            for (size_t i = 0; i < size; i++) {
                terminal_putchar(buffer[i]);
            }
            print("\n");
        } else {
            print("Errore nella lettura del file\n");
        }
    } else {
        // Comando non riconosciuto
        terminal_set_color(vga_entry_color(VGA_COLOR_RED, VGA_COLOR_BLACK));
        print("Comando non riconosciuto: ");
        print(cmd);
        print("\nDigita 'help' per vedere i comandi disponibili.\n");
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    }
}