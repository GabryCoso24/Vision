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
char map_unicode_to_ascii(uint32_t codepoint);
void terminal_putchar_utf8(const char* str, size_t* pos);

#endif // UTF8_H