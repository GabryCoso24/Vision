#ifndef UTF8_H
#define UTF8_H
#ifndef UTF8_H
#define UTF8_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

// Costanti per l'analisi UTF-8
#define UTF8_1BYTE_MASK   0x80  // 10000000
#define UTF8_1BYTE_PATTERN 0x00  // 00000000 (ASCII)
#define UTF8_2BYTE_MASK   0xE0  // 11100000
#define UTF8_2BYTE_PATTERN 0xC0  // 11000000
#define UTF8_3BYTE_MASK   0xF0  // 11110000
#define UTF8_3BYTE_PATTERN 0xE0  // 11100000
#define UTF8_4BYTE_MASK   0xF8  // 11111000
#define UTF8_4BYTE_PATTERN 0xF0  // 11110000
#define UTF8_CONT_MASK    0xC0  // 11000000
#define UTF8_CONT_PATTERN 0x80  // 10000000

// Funzioni per la gestione UTF-8
bool is_utf8_start(unsigned char c);
int utf8_char_length(unsigned char c);
uint32_t utf8_to_unicode(const unsigned char* utf8_char, int* bytes_read);
void terminal_putchar_utf8(const char* str, size_t* pos);

#endif // UTF8_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Definizioni per supporto UTF-8
#define UTF8_1BYTE_MASK 0x80        // 10000000
#define UTF8_1BYTE_PATTERN 0x00     // 00000000
#define UTF8_2BYTE_MASK 0xE0        // 11100000
#define UTF8_2BYTE_PATTERN 0xC0     // 11000000
#define UTF8_3BYTE_MASK 0xF0        // 11110000
#define UTF8_3BYTE_PATTERN 0xE0     // 11100000
#define UTF8_4BYTE_MASK 0xF8        // 11111000
#define UTF8_4BYTE_PATTERN 0xF0     // 11110000
#define UTF8_CONT_MASK 0xC0         // 11000000
#define UTF8_CONT_PATTERN 0x80      // 10000000

// Funzioni di supporto UTF-8
bool is_utf8_start(unsigned char c);
int utf8_char_length(unsigned char c);
uint32_t utf8_to_unicode(const unsigned char* utf8_char, int* bytes_read);
void terminal_putchar_utf8(const char* str, size_t* pos);
#ifndef UTF8_H
#define UTF8_H
#ifndef UTF8_H
#define UTF8_H

#include <stdint.h>

// Funzioni per la gestione UTF-8
uint32_t utf8_decode(const char* str, int* len);
void utf8_encode(uint32_t codepoint, char* buffer, int* len);

// Conversione da Unicode a ASCII (approssimata)
char utf8_to_ascii(uint32_t codepoint);

#endif // UTF8_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Maschere per l'identificazione dei byte UTF-8
#define UTF8_CONT_PATTERN 0x80  // 10xxxxxx (byte di continuazione)
#define UTF8_CONT_MASK 0xC0     // Maschera per identificare byte di continuazione
#define UTF8_1BYTE_PATTERN 0x00 // 0xxxxxxx (ASCII)
#define UTF8_1BYTE_MASK 0x80    // Maschera per identificare byte singolo (ASCII)
#define UTF8_2BYTE_PATTERN 0xC0 // 110xxxxx (inizio sequenza 2 byte)
#define UTF8_2BYTE_MASK 0xE0    // Maschera per identificare inizio sequenza 2 byte
#define UTF8_3BYTE_PATTERN 0xE0 // 1110xxxx (inizio sequenza 3 byte)
#define UTF8_3BYTE_MASK 0xF0    // Maschera per identificare inizio sequenza 3 byte
#define UTF8_4BYTE_PATTERN 0xF0 // 11110xxx (inizio sequenza 4 byte)
#define UTF8_4BYTE_MASK 0xF8    // Maschera per identificare inizio sequenza 4 byte

// Funzioni per la gestione UTF-8
bool is_utf8_start(unsigned char c);
int utf8_char_length(unsigned char c);
uint32_t utf8_to_unicode(const unsigned char* utf8_char, int* bytes_read);
char map_unicode_to_ascii(uint32_t codepoint);
void terminal_putchar_utf8(const char* str, size_t* pos);

#endif // UTF8_H
#endif // UTF8_H
