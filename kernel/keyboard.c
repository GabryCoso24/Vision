#include "include/keyboard.h"
#include "include/terminal.h"
#include "include/string.h"
#include "include/utf8.h" // Assuming this header provides uint32_t and related types

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

#define LCTRL   0x1D    // Left Control scancode
#define RCTRL   0x1D    // Right Control scancode

// Layout attuale
static keyboard_layout_t current_layout = KB_LAYOUT_IT;

static bool ctrl_pressed = false;

// Tabella di mappatura UTF-8 per layout internazionali
typedef struct {
    uint8_t scancode;
    uint32_t codepoint;  // Unicode codepoint
} utf8_mapping_t;

// Mappature UTF-8 per il layout italiano
static const utf8_mapping_t it_utf8_mappings[] = {
    {0x27, 0x00E8},  // è (e con accento grave)
    {0x28, 0x00F9},  // ù (u con accento grave)
    {0x1A, 0x00E9},  // é (e con accento acuto)
    {0x1B, 0x00EC},  // ì (i con accento grave)
    {0x2B, 0x00F2},  // ò (o con accento grave)
    {0x1E, 0x00E0},  // à (a con accento grave)
    {0x00, 0x00}     // fine della tabella
};

// Mappature UTF-8 per il layout francese
static const utf8_mapping_t fr_utf8_mappings[] = {
    {0x28, 0x00E7},  // ç (c cediglia)
    {0x1A, 0x00E9},  // é (e con accento acuto)
    {0x1B, 0x00E8},  // è (e con accento grave)
    {0x2B, 0x00E0},  // à (a con accento grave)
    {0x0C, 0x00F9},  // ù (u con accento grave)
    {0x00, 0x00}     // fine della tabella
};

// Mappature UTF-8 per il layout tedesco
static const utf8_mapping_t de_utf8_mappings[] = {
    {0x27, 0x00E4},  // ä (a umlaut)
    {0x28, 0x00F6},  // ö (o umlaut)
    {0x1A, 0x00FC},  // ü (u umlaut)
    {0x2B, 0x00DF},  // ß (eszett)
    {0x00, 0x00}     // fine della tabella
};

// Mappature UTF-8 per il layout spagnolo
static const utf8_mapping_t es_utf8_mappings[] = {
    {0x28, 0x00F1},  // ñ (n tilde)
    {0x1A, 0x00E9},  // é (e con accento acuto)
    {0x1B, 0x00ED},  // í (i con accento acuto)
    {0x2B, 0x00F3},  // ó (o con accento acuto)
    {0x0C, 0x00FA},  // ú (u con accento acuto)
    {0x00, 0x00}     // fine della tabella
};

// Stato dei modificatori
static key_modifiers_t modifiers = {false, false, false, false};

// Nomi dei layout
static const char* layout_names[KB_LAYOUT_COUNT] = {
    "us",  // US - Inglese USA
    "it",  // IT - Italiano
    "fr",  // FR - Francese
    "de",  // DE - Tedesco
    "es"   // ES - Spagnolo
};

// Layout di tastiera US standard (QWERTY)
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
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '\'', 'i', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', 'e', '+', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'o', 'a', '\\', 0, 'u',  // 'a' anziché '\'' nella posizione 40
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '-', 0, '*', 0, ' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Layout IT con SHIFT - CORRETTO 
static const char it_layout_shift[128] = {
    0, 27, '!', '"', 0xA3, '$', '%', '&', '/', '(', ')', '=', '?', '^', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', 'E', '*', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'O', 'A', '|', 0, 'U',  // 'A' anziché '"' nella posizione 40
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


// Imposta il layout della tastiera
bool keyboard_set_layout(keyboard_layout_t layout) {
    if (layout >= KB_LAYOUT_COUNT)
    return false;
    
    current_layout = layout;
    return true;
}

// Ottieni il layout attuale
keyboard_layout_t keyboard_get_current_layout(void) {
    return current_layout;
}

// Ottieni il nome del layout specificato
const char* keyboard_get_layout_name(keyboard_layout_t layout) {
    if (layout >= KB_LAYOUT_COUNT)
    return "sconosciuto";
    
    return layout_names[layout];
}

// Legge un byte da una porta I/O
uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Scrive un byte su una porta I/O
void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

// Ottieni il codepoint UTF-8 in base allo scancode e al layout corrente
uint32_t get_utf8_codepoint(uint8_t scancode) {
    const utf8_mapping_t* mappings = NULL;
    
    // Seleziona la tabella di mappatura in base al layout corrente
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


// Gestisce gli scancodes delle combinazioni di tasti speciali e modificatori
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
            // Toggle caps lock solo alla pressione, non al rilascio
            modifiers.caps_lock = !modifiers.caps_lock;
        }
        break;
        case 0x26:  // L key (per combinazione Ctrl+Alt+L per cambiare layout)
        if (is_keydown && modifiers.ctrl_pressed && modifiers.alt_pressed) {
            // Cambia layout ciclicamente
            keyboard_layout_t next_layout = (current_layout + 1) % KB_LAYOUT_COUNT;
            keyboard_set_layout(next_layout);
            
            // In un sistema reale, qui potremmo mostrare un messaggio all'utente
            const char* layout_name = keyboard_get_layout_name(next_layout);
            terminal_putchar('\n');
            print("Layout tastiera cambiato a: ");
            print(layout_name);
            terminal_putchar('\n');
        }
        break;
    }
}

// Converte uno scancode nel carattere corrispondente usando il layout attuale
char scancode_to_ascii(uint8_t scancode) {
    // Verifica se è un carattere valido
    // Verifica se è un carattere valido
    if (scancode >= 128)
    return 0;
    
    // Determina se usare il layout normale o shift in base ai modificatori
    bool use_shift = modifiers.shift_pressed ^ modifiers.caps_lock;
    
    // CASO SPECIALE: Gestione del conflitto per il tasto 'a' nel layout italiano
    // Se il layout è italiano e scancode è 0x1E (tasto 'a')
    if (current_layout == KB_LAYOUT_IT && scancode == 0x1E) {
        // Se Alt è premuto, trattiamo come 'à' (carattere UTF-8)
        if (modifiers.alt_pressed) {
            return use_shift ? 'A' : 'a';  // Semplificazione: torniamo solo a/A per ora
        } else {
            // Altrimenti, è una normale 'a/A'
            return use_shift ? 'A' : 'a';
        }
    }
    
    
    // Verifica se il carattere è un carattere UTF-8 speciale per il layout corrente
    // Note: This function is named scancode_to_ascii but attempts UTF-8 mapping.
    // The current implementation just returns '?' for UTF-8 codepoints.
    // A proper implementation would convert the codepoint to a UTF-8 byte sequence.
    uint32_t codepoint = get_utf8_codepoint(scancode);
    if (codepoint != 0) {
        // Semplice approssimazione ASCII dei caratteri speciali
        // Normally richiederebbe conversione UTF-8 completa
        // Returning '?' as a placeholder for non-ASCII characters.
        return '?';
    }
    
    // Seleziona il layout corretto in base al layout attuale e a shift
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
    
    return layout[scancode];
}

// Legge un character dalla tastiera (PS/2)
char read_key(void) {
    uint8_t scancode;
    char c;
    
    do {
        // Verifica se il buffer della tastiera ha dati
        if ((inb(0x64) & 1) == 0) {
            // No data, pause briefly to avoid busy-waiting excessively
            __asm__ volatile ("pause");
            continue;
        }
        
        // Leggi il scancode
        scancode = inb(0x60);
        
        // Determina se è un rilascio di tasto (bit 7 attivo)
        bool is_keydown = !(scancode & 0x80);
        uint8_t clean_scancode = scancode & 0x7F;
        
        // Gestisci i tasti modificatori
        handle_special_keys(clean_scancode, is_keydown);
        
        // If it's a key release or a special key handled by handle_special_keys
        // (which returns true if it handled the key), continue the loop.
        // handle_special_keys doesn't return bool in the PS/2 version,
        // so we just check if it's a keydown and if scancode_to_ascii returns a printable char.
        if (!is_keydown)
        continue;
        
        // Convert scancode to ASCII/char using the current layout
        c = scancode_to_ascii(clean_scancode);
        
        // If it's a valid character (non-zero), return it
        // Note: scancode_to_ascii might return '?' for UTF-8 chars.
        // If it returns 0, it means no mapping was found for this scancode
        // in the selected layout (e.g., function keys, numpad keys without numlock, etc.)
        if (c != 0)
        return c;
        
    } while (1); // Loop indefinitely until a printable character is found
}

uint8_t keyboard_read_scancode(void) {
    while (!(inb(KEYBOARD_STATUS_PORT) & 1));
    return inb(KEYBOARD_DATA_PORT);
}

char keyboard_getchar(void) {
    uint8_t scancode = keyboard_read_scancode();
    
    // Handle control keys
    if (scancode == LCTRL || scancode == RCTRL) {
        ctrl_pressed = true;
        return 0;
    }
    if (scancode == (LCTRL | 0x80) || scancode == (RCTRL | 0x80)) {
        ctrl_pressed = false;
        return 0;
    }
    
    char c = scancode_to_ascii(scancode);
    if (ctrl_pressed && c >= 'a' && c <= 'z') {
        return CTRL_KEY(c);
    }
    
    return c;
}