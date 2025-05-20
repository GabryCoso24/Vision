#ifndef STRING_H
#define STRING_H

#include <stddef.h>

// Funzioni di manipolazione delle stringhe
int strcmp(const char* s1, const char* s2);
int starts_with(const char* str, const char* prefix);
char* strcpy(char* dest, const char* src);
size_t strlen(const char* str);

#endif // STRING_H
