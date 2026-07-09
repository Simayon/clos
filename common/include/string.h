#ifndef INCLUDE_STRING_H
#define INCLUDE_STRING_H

/**
 * @file string.h
 * @brief Freestanding string/memory helpers (no libc available)
 */

#include "types.h"

/**
 * @brief Calculate string length
 * @param str Null-terminated string
 * @return Length excluding the null terminator
 */
unsigned int strlen(const char *str);

/**
 * @brief Compare two strings
 * @param s1 First string
 * @param s2 Second string
 * @return 0 if equal, negative if s1 < s2, positive if s1 > s2
 */
int strcmp(const char *s1, const char *s2);

/**
 * @brief Copy a null-terminated string
 * @param dest Destination buffer
 * @param src Source string
 * @return dest
 */
char *strcpy(char *dest, const char *src);

/**
 * @brief Copy raw memory
 * @param dest Destination
 * @param src Source
 * @param n Number of bytes
 * @return dest
 */
void *memcpy(void *dest, const void *src, unsigned int n);

/**
 * @brief Fill memory with a byte value
 * @param s Destination
 * @param c Value to write (truncated to a byte)
 * @param n Number of bytes
 * @return s
 */
void *memset(void *s, int c, unsigned int n);

/**
 * @brief Convert an unsigned integer to a string in the given base
 * @param num Value to convert
 * @param str Output buffer, must be large enough for the result
 * @param base Numeric base (2-36)
 */
void itoa(uint32_t num, char *str, int base);

#endif /* INCLUDE_STRING_H */
