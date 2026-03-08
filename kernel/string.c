/**
 * @file string.c
 * @brief Standard C library string functions implementation
 * 
 * Provides memory and string manipulation functions for kernel use.
 * These are bare-metal implementations without dependencies on external libc.
 */

#include "include/string.h"

/**
 * @brief Copy memory area byte by byte
 * Simple memcpy implementation - no overlap handling
 */
void* memcpy(void* dest, const void* src, size_t n) {
    unsigned char* d = dest;
    const unsigned char* s = src;
    while (n--) *d++ = *s++;
    return dest;
}

/**
 * @brief Fill memory with a repeating byte value
 * Initializes memory area with consistent byte pattern
 */
void* memset(void* s, int c, size_t n) {
    unsigned char* p = s;
    while (n--) *p++ = (unsigned char)c;
    return s;
}

/**
 * @brief Calculate length of null-terminated string
 * Returns count of characters before null terminator
 */
size_t strlen(const char* s) {
    const char* p = s;
    while (*p) p++;
    return p - s;
}

/**
 * @brief Copy string without bounds checking
 * WARNING: Can cause buffer overflow if dest is too small
 */
char* strcpy(char* dest, const char* src) {
    char* d = dest;
    while ((*d++ = *src++));
    return dest;
}

/**
 * @brief Copy up to n bytes of string with padding
 * Safer alternative to strcpy with size limit
 */
char* strncpy(char* dest, const char* src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i] != '\0'; i++)
        dest[i] = src[i];
    for (; i < n; i++)
        dest[i] = '\0';
    return dest;
}

/**
 * @brief Concatenate strings
 * Appends src to end of dest (no bounds checking)
 */
char* strcat(char* dest, const char* src) {
    char* d = dest + strlen(dest);
    while ((*d++ = *src++));
    return dest;
}

/**
 * @brief Find first occurrence of character in string
 * Returns pointer to character or NULL if not found
 */
const char* strchr(const char* s, int c) {
    while (*s != (char)c) {
        if (!*s++) return NULL;
    }
    return s;
}

// Static pointer for strtok state tracking
static char* strtok_last = NULL;

/**
 * @brief Tokenize string on delimiters
 * Pass NULL on subsequent calls to continue tokenizing
 */
char* strtok(char* str, const char* delim) {
    if (str) strtok_last = str;
    if (!strtok_last) return NULL;
    
    // Skip leading delimiters
    while (*strtok_last && strchr(delim, *strtok_last)) strtok_last++;
    if (!*strtok_last) return NULL;
    
    char* token = strtok_last;
    // Find end of token
    while (*strtok_last && !strchr(delim, *strtok_last)) strtok_last++;
    
    if (*strtok_last) {
        *strtok_last = '\0';
        strtok_last++;
    } else {
        strtok_last = NULL;
    }
    
    return token;
}

/**
 * @brief Compare two strings lexicographically
 * Returns 0 if equal, negative if s1<s2, positive if s1>s2
 */
int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char*)s1 - *(unsigned char*)s2;
}

/**
 * @brief Move memory area with overlap handling
 * Handles overlapping source and destination correctly
 * Uses backward copy if regions overlap
 */
void* memmove(void* dest, const void* src, size_t n) {
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;
    
    if (d < s) {
        // Forward copy: src is after dest, no overlap risk
        while (n--) {
            *d++ = *s++;
        }
    } else {
        // Backward copy: src is before dest, copy from end to avoid overlap
        d += n;
        s += n;
        while (n--) {
            *--d = *--s;
        }
    }
    
    return dest;
}