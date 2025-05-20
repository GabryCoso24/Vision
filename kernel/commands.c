#include "include/commands.h"
#include "include/terminal.h"
#include "include/string.h"

// Versione del sistema operativo
const char* VISION_VERSION = "0.1 Beta";

// Esegue il comando inserito
void execute_command(const char* command) {
    // Salva il colore originale
    uint8_t original_color = terminal_color;
    
    // Comando vuoto
    if (strlen(command) == 0) {
        return;
    }
    
    if (strcmp(command, "vision --help") == 0) {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
        print("Comandi disponibili:\n");
        print("  help           - Mostra questo messaggio di aiuto\n");
        print("  version        - Mostra la versione del sistema operativo\n");
        print("  clear          - Pulisci lo schermo\n");
        print("  color          - Cambia il colore del testo (color <num>)\n");
        print("  echo <testo>   - Mostra il testo specificato\n");
        print("  vision --help  - Mostra informazioni sul sistema\n");
    }
    // Comando 'version'
    else if (strcmp(command, "vision --version") == 0) {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
        print("Vision OS versione ");
        print(VISION_VERSION);
        print("\n");
    }
    // Comando 'clear'
    else if (strcmp(command, "clear") == 0) {
        terminal_initialize();
    }
    // Comando per cambiare colore: 'color <num>'
    else if (starts_with(command, "vision --color ")) {
        // Estrai il numero del colore (es. "color 2" -> 2)
        int color_num = command[14] - '0';
        if (color_num >= 0 && color_num <= 15) {
            terminal_set_color(vga_entry_color(color_num, VGA_COLOR_BLACK));
            print("Colore cambiato!\n");
        } else {
            terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
            print("Errore: numero di colore non valido (0-15)\n");
        }
    }
    // Comando 'echo'
    else if (starts_with(command, "vision --echo ")) {
        // Estrai il testo dopo "vision --echo "
        const char* text = command + 14;
        print(text);
        print("\n");
    }
    // Comando 'vision --help'
    else if (strcmp(command, "vision --info") == 0) {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
        print("=== Vision OS ===\n");
        print("Un sistema operativo minimalista per architettura x86_64.\n\n");
        
        print("Versione: ");
        print(VISION_VERSION);
        print("\n\n");
        
        print("Caratteristiche:\n");
        print("- Kernel scritto in C\n");
        print("- Supporto per tastiera PS/2 di base\n");
        print("- Shell di comandi minimalista\n");
        print("- Output testuale in modalità VGA\n");
        print("- Supporto per caratteri UTF-8\n\n");
        
        print("Uso: Digitare 'help' per vedere i comandi disponibili\n");
    }
    // Comando 'utf8-test'
    else if (strcmp(command, "vision --utf8-test") == 0) {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
        print("Test UTF-8: è ò à ù ì € ß Ä Ö Ü ñ\n");
    }
    // Comando non riconosciuto
    else {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
        print("Comando non riconosciuto: ");
        print(command);
        print("\nDigitare 'help' per vedere i comandi disponibili.\n");
    }
    
    // Ripristina il colore originale
    terminal_set_color(original_color);
}
