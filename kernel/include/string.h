#ifndef STRING_H
#define STRING_H

#include <stddef.h>

/**
 * @file string.h
 * @brief Standard C string library functions
 * 
 * Provides essential string and memory manipulation functions
 * compatible with standard C library (string.h and string.h equivalents)
 */

/* Memory Operations */

/**
 * @brief Copy memory area (byte by byte)
 * @param dest Destination memory address
 * @param src Source memory address
 * @param n Number of bytes to copy
 * @return Pointer to destination
 */
void* memcpy(void* dest, const void* src, size_t n);

/**
 * @brief Fill memory with a value
 * @param s Memory area to fill
 * @param c Byte value to fill with
 * @param n Number of bytes to fill
 * @return Pointer to memory area
 */
void* memset(void* s, int c, size_t n);

/* String Operations */

/**
 * @brief Calculate string length
 * @param s Null-terminated string
 * @return Length of string (excluding null terminator)
 */
size_t strlen(const char* s);

/**
 * @brief Copy string (unchecked, can overflow)
 * @param dest Destination buffer
 * @param src Source string
 * @return Pointer to destination
 */
char* strcpy(char* dest, const char* src);

/**
 * @brief Copy at most n bytes of string
 * @param dest Destination buffer
 * @param src Source string
 * @param n Maximum bytes to copy
 * @return Pointer to destination
 */
char* strncpy(char* dest, const char* src, size_t n);

/**
 * @brief Concatenate strings
 * @param dest Destination buffer
 * @param src String to append
 * @return Pointer to destination
 */
char* strcat(char* dest, const char* src);

/**
 * @brief Tokenize string (strtok equivalent)
 * @param str String to tokenize (NULL to continue)
 * @param delim Delimiter characters
 * @return Next token or NULL if no more tokens
 */
char* strtok(char* str, const char* delim);

/**
 * @brief Find character in string
 * @param s String to search
 * @param c Character to find
 * @return Pointer to first occurrence or NULL
 */
const char* strchr(const char* s, int c);

/**
 * @brief Compare strings
 * @param s1 First string
 * @param s2 Second string
 * @return 0 if equal, <0 if s1<s2, >0 if s1>s2
 */
int strcmp(const char* s1, const char* s2);

/**
 * @brief Move memory area (handles overlapping regions)
 * @param dest Destination memory address
 * @param src Source memory address
 * @param n Number of bytes to move
 * @return Pointer to destination
 */
void* memmove(void* dest, const void* src, size_t n);

#endif // STRING_H