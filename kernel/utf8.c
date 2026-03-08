#include "include/utf8.h"
#include "include/terminal.h"

// Controlla se il carattere è l'inizio di una sequenza UTF-8
bool is_utf8_start(unsigned char c) {
    return ((c & UTF8_1BYTE_MASK) == UTF8_1BYTE_PATTERN) ||  // ASCII
           ((c & UTF8_2BYTE_MASK) == UTF8_2BYTE_PATTERN) ||  // 2-byte
           ((c & UTF8_3BYTE_MASK) == UTF8_3BYTE_PATTERN) ||  // 3-byte
           ((c & UTF8_4BYTE_MASK) == UTF8_4BYTE_PATTERN);    // 4-byte
}

// Determina la lunghezza in byte di un carattere UTF-8
int utf8_char_length(unsigned char c) {
    if ((c & UTF8_1BYTE_MASK) == UTF8_1BYTE_PATTERN) return 1;
    if ((c & UTF8_2BYTE_MASK) == UTF8_2BYTE_PATTERN) return 2;
    if ((c & UTF8_3BYTE_MASK) == UTF8_3BYTE_PATTERN) return 3;
    if ((c & UTF8_4BYTE_MASK) == UTF8_4BYTE_PATTERN) return 4;
    return 1; // Default per caratteri non validi
}

// Converte un carattere UTF-8 in codepoint Unicode
uint32_t utf8_to_unicode(const unsigned char* utf8_char, int* bytes_read) {
    uint32_t codepoint = 0;
    
    // Determina lunghezza e calcola codepoint
    if ((utf8_char[0] & UTF8_1BYTE_MASK) == UTF8_1BYTE_PATTERN) {
        // ASCII
        *bytes_read = 1;
        return utf8_char[0];
    } else if ((utf8_char[0] & UTF8_2BYTE_MASK) == UTF8_2BYTE_PATTERN) {
        // 2 byte sequence
        *bytes_read = 2;
        codepoint = ((utf8_char[0] & 0x1F) << 6) | (utf8_char[1] & 0x3F);
    } else if ((utf8_char[0] & UTF8_3BYTE_MASK) == UTF8_3BYTE_PATTERN) {
        // 3 byte sequence
        *bytes_read = 3;
        codepoint = ((utf8_char[0] & 0x0F) << 12) | 
                   ((utf8_char[1] & 0x3F) << 6) | 
                    (utf8_char[2] & 0x3F);
    } else if ((utf8_char[0] & UTF8_4BYTE_MASK) == UTF8_4BYTE_PATTERN) {
        // 4 byte sequence
        *bytes_read = 4;
        codepoint = ((utf8_char[0] & 0x07) << 18) |
                   ((utf8_char[1] & 0x3F) << 12) |
                   ((utf8_char[2] & 0x3F) << 6) |
                    (utf8_char[3] & 0x3F);
    } else {
        // Carattere non valido
        *bytes_read = 1;
        return '?';
    }
    
    return codepoint;
}

// Mappa un codepoint Unicode al carattere Code Page 437 (VGA text mode)
char map_unicode_to_ascii(uint32_t codepoint) {
    // Gestisci alcuni caratteri comuni con accenti usando Code Page 437
    switch (codepoint) {
        // Lettere accentate italiane (Code Page 437)
        case 0x00E0: return 0x85; // à (133)
        case 0x00E8: return 0x8A; // è (138)
        case 0x00E9: return 0x82; // é (130)
        case 0x00EC: return 0x8D; // ì (141)
        case 0x00F2: return 0x95; // ò (149)
        case 0x00F9: return 0x97; // ù (151)
        case 0x002B: return '+';  // + (43)
        
        // Caratteri tedeschi (Code Page 437)
        case 0x00E4: return 0x84; // ä (132)
        case 0x00F6: return 0x94; // ö (148)
        case 0x00FC: return 0x81; // ü (129)
        case 0x00DF: return 0xE1; // ß (225)
        
        // Caratteri francesi/spagnoli (Code Page 437)
        case 0x00E7: return 0x87; // ç (135)
        case 0x00F1: return 0xA4; // ñ (164)
        
        // Altri casi
        default:
            // Se è nell'intervallo ASCII, ritorna il carattere stesso
            if (codepoint < 128) {
                return (char)codepoint;
            }
            // Altrimenti ritorna un punto interrogativo
            return '?';
    }
}

// Funzione principale per visualizzare caratteri UTF-8 nel terminale
void terminal_putchar_utf8(const char* str, size_t* pos) {
    unsigned char c = (unsigned char)str[*pos];
    
    // Se è un carattere ASCII standard, utilizzalo direttamente
    if ((c & UTF8_1BYTE_MASK) == UTF8_1BYTE_PATTERN) {
        terminal_putchar(c);
        (*pos)++;
        return;
    }
    
    // Altrimenti, gestisci come UTF-8
    int bytes_read = 0;
    uint32_t codepoint = utf8_to_unicode((const unsigned char*)&str[*pos], &bytes_read);
    
    // Mappa il codepoint a un carattere ASCII approssimato
    char ascii_char = map_unicode_to_ascii(codepoint);
    terminal_putchar(ascii_char);
    
    // Aumenta la posizione del numero di byte letti
    (*pos) += bytes_read;
}