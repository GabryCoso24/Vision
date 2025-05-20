#include "include/utf8.h"
#include "include/terminal.h"
#include "include/utf8.h"

// Decodifica una stringa UTF-8 e restituisce il codepoint Unicode
// Semplificato per il sistema minimo
uint32_t utf8_decode(const char* str, int* len) {
    if (!str || !len)
        return 0;

    uint8_t byte = (uint8_t)str[0];
    uint32_t codepoint = 0;
    int bytes = 0;

    // Determina quanti byte occupa il carattere
    if ((byte & 0x80) == 0) {
        // ASCII standard (0xxxxxxx)
        codepoint = byte;
        bytes = 1;
    } else if ((byte & 0xE0) == 0xC0) {
        // 2 byte (110xxxxx 10xxxxxx)
        codepoint = byte & 0x1F;
        bytes = 2;
    } else if ((byte & 0xF0) == 0xE0) {
        // 3 byte (1110xxxx 10xxxxxx 10xxxxxx)
        codepoint = byte & 0x0F;
        bytes = 3;
    } else if ((byte & 0xF8) == 0xF0) {
        // 4 byte (11110xxx 10xxxxxx 10xxxxxx 10xxxxxx)
        codepoint = byte & 0x07;
        bytes = 4;
    } else {
        // Sequenza non valida
        *len = 1;
        return 0xFFFD; // Carattere sostitutivo Unicode
    }

    // Leggi i byte rimanenti
    for (int i = 1; i < bytes; i++) {
        byte = (uint8_t)str[i];
        if ((byte & 0xC0) != 0x80) {
            // Byte non valido, dovrebbe iniziare con 10xxxxxx
            *len = i;
            return 0xFFFD;
        }
        codepoint = (codepoint << 6) | (byte & 0x3F);
    }

    *len = bytes;
    return codepoint;
}

// Codifica un codepoint Unicode in UTF-8
void utf8_encode(uint32_t codepoint, char* buffer, int* len) {
    if (!buffer || !len)
        return;

    if (codepoint < 0x80) {
        // ASCII standard (0xxxxxxx)
        buffer[0] = (char)codepoint;
        *len = 1;
    } else if (codepoint < 0x800) {
        // 2 byte (110xxxxx 10xxxxxx)
        buffer[0] = (char)(0xC0 | (codepoint >> 6));
        buffer[1] = (char)(0x80 | (codepoint & 0x3F));
        *len = 2;
    } else if (codepoint < 0x10000) {
        // 3 byte (1110xxxx 10xxxxxx 10xxxxxx)
        buffer[0] = (char)(0xE0 | (codepoint >> 12));
        buffer[1] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
        buffer[2] = (char)(0x80 | (codepoint & 0x3F));
        *len = 3;
    } else if (codepoint < 0x110000) {
        // 4 byte (11110xxx 10xxxxxx 10xxxxxx 10xxxxxx)
        buffer[0] = (char)(0xF0 | (codepoint >> 18));
        buffer[1] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
        buffer[2] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
        buffer[3] = (char)(0x80 | (codepoint & 0x3F));
        *len = 4;
    } else {
        // Codepoint non valido, codifica carattere sostitutivo
        buffer[0] = (char)0xEF;
        buffer[1] = (char)0xBF;
        buffer[2] = (char)0xBD;
        *len = 3;
    }
}

// Conversione approssimata da Unicode a ASCII
char utf8_to_ascii(uint32_t codepoint) {
    // Mappa alcuni codepoint Unicode comuni a equivalenti ASCII
    switch (codepoint) {
        // Lettere accentate latine comuni
        case 0x00E0: return 'a'; // à
        case 0x00E8: return 'e'; // è
        case 0x00E9: return 'e'; // é
        case 0x00EC: return 'i'; // ì
        case 0x00F2: return 'o'; // ò
        case 0x00F9: return 'u'; // ù
        
        // Lettere con dieresi
        case 0x00E4: return 'a'; // ä
        case 0x00F6: return 'o'; // ö
        case 0x00FC: return 'u'; // ü
        
        // Altri caratteri speciali
        case 0x00F1: return 'n'; // ñ
        case 0x00DF: return 's'; // ß
        case 0x00E7: return 'c'; // ç
        
        // Simboli comuni
        case 0x20AC: return 'E'; // €
        case 0x00A3: return 'L'; // £
        case 0x00A5: return 'Y'; // ¥
        
        default:
            if (codepoint < 128) {
                return (char)codepoint; // Caratteri ASCII standard
            } else {
                return '?'; // Fallback per caratteri non mappabili
            }
    }
}
// Verifica se il byte è l'inizio di una sequenza UTF-8
bool is_utf8_start(unsigned char c) {
    return (c & UTF8_1BYTE_MASK) != UTF8_CONT_PATTERN;
}

// Determina la lunghezza di un carattere UTF-8 in base al primo byte
int utf8_char_length(unsigned char c) {
    if ((c & UTF8_1BYTE_MASK) == UTF8_1BYTE_PATTERN) {
        return 1;
    } else if ((c & UTF8_2BYTE_MASK) == UTF8_2BYTE_PATTERN) {
        return 2;
    } else if ((c & UTF8_3BYTE_MASK) == UTF8_3BYTE_PATTERN) {
        return 3;
    } else if ((c & UTF8_4BYTE_MASK) == UTF8_4BYTE_PATTERN) {
        return 4;
    }
    return 1; // Default a 1 per caratteri non riconosciuti
}

int utf8_sequence_length(unsigned char c) { // Or similar name and signature
    if ((c & UTF8_1BYTE_MASK) == UTF8_1BYTE_PATTERN) {
        return 1;
    } else if ((c & UTF8_2BYTE_MASK) == UTF8_2BYTE_PATTERN) {
        return 2;
    } else if ((c & UTF8_3BYTE_MASK) == UTF8_3BYTE_PATTERN) { // Line 241
        return 3;
    } else if ((c & UTF8_4BYTE_MASK) == UTF8_4BYTE_PATTERN) { // Line 243
        return 4;
    }
    // Line 246:
    return 1; // Default for unrecognized or single byte if not caught earlier
} // Line 247: Closing brace for this function

// Converte una sequenza UTF-8 in un codepoint Unicode
uint32_t utf8_to_unicode(const unsigned char* utf8_char, int* bytes_read) {
    uint32_t codepoint = 0;
    int length = utf8_char_length(utf8_char[0]);
    
    *bytes_read = length;
    
    switch (length) {
        case 1:
            return utf8_char[0];
        case 2:
            codepoint = ((utf8_char[0] & 0x1F) << 6) | (utf8_char[1] & 0x3F);
            break;
        case 3:
            codepoint = ((utf8_char[0] & 0x0F) << 12) | 
                       ((utf8_char[1] & 0x3F) << 6) | 
                        (utf8_char[2] & 0x3F);
            break;
        case 4:
            codepoint = ((utf8_char[0] & 0x07) << 18) | 
                       ((utf8_char[1] & 0x3F) << 12) | 
                       ((utf8_char[2] & 0x3F) << 6) | 
                        (utf8_char[3] & 0x3F);
            break;
    }
    
    return codepoint;
}

// Mappa un codepoint Unicode al carattere ASCII più vicino
char map_unicode_to_ascii(uint32_t codepoint) {
    // Caratteri ASCII standard (ritorna direttamente)
    if (codepoint < 128) {
        return (char)codepoint;
    }
    
    // Mappatura di caratteri comuni non-ASCII a equivalenti ASCII
    switch (codepoint) {
        // Lettere accentate -> equivalenti non accentate
        case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3: case 0x00E4: case 0x00E5: 
            return 'a'; // à, á, â, ã, ä, å -> a
        case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x00C4: case 0x00C5: 
            return 'A'; // À, Á, Â, Ã, Ä, Å -> A
        case 0x00E8: case 0x00E9: case 0x00EA: case 0x00EB: 
            return 'e'; // è, é, ê, ë -> e
        case 0x00C8: case 0x00C9: case 0x00CA: case 0x00CB: 
            return 'E'; // È, É, Ê, Ë -> E
        case 0x00EC: case 0x00ED: case 0x00EE: case 0x00EF: 
            return 'i'; // ì, í, î, ï -> i
        case 0x00CC: case 0x00CD: case 0x00CE: case 0x00CF: 
            return 'I'; // Ì, Í, Î, Ï -> I
        case 0x00F2: case 0x00F3: case 0x00F4: case 0x00F5: case 0x00F6: 
            return 'o'; // ò, ó, ô, õ, ö -> o
        case 0x00D2: case 0x00D3: case 0x00D4: case 0x00D5: case 0x00D6: 
            return 'O'; // Ò, Ó, Ô, Õ, Ö -> O
        case 0x00F9: case 0x00FA: case 0x00FB: case 0x00FC: 
            return 'u'; // ù, ú, û, ü -> u
        case 0x00D9: case 0x00DA: case 0x00DB: case 0x00DC: 
            return 'U'; // Ù, Ú, Û, Ü -> U
        case 0x00F1: 
            return 'n'; // ñ -> n
        case 0x00D1: 
            return 'N'; // Ñ -> N
        case 0x00E7: 
            return 'c'; // ç -> c
        case 0x00C7: 
            return 'C'; // Ç -> C
            
        // Simboli comuni
        case 0x20AC: return 'E'; // € -> E
        case 0x00A3: return 'L'; // £ -> L
        case 0x00A5: return 'Y'; // ¥ -> Y
        case 0x00A9: return 'c'; // © -> c
        case 0x00AE: return 'r'; // ® -> r
        
        // Altri caratteri speciali
        case 0x2018: case 0x2019: return '\''; // ' ' -> '
        case 0x201C: case 0x201D: return '"';  // " " -> "
        case 0x2013: case 0x2014: return '-';  // – — -> -
        
        default:
            return '?'; // Carattere non riconosciuto
    }
}

// Visualizza un carattere UTF-8 nel terminale
void terminal_putchar_utf8(const char* str, size_t* pos) {
    int bytes_read = 0;
    uint32_t codepoint = utf8_to_unicode((const unsigned char*)&str[*pos], &bytes_read);
    
    // Incrementa la posizione del numero di byte letti
    *pos += bytes_read - 1; // -1 perché il ciclo chiamante incrementerà di 1
    
    // Mappa Unicode -> ASCII e visualizza
    char ascii = map_unicode_to_ascii(codepoint);
    terminal_putchar(ascii);
}