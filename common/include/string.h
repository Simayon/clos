#ifndef INCLUDE_STRING_H
#define INCLUDE_STRING_H

#include "types.h"

/**
 * @brief Calculate string length
 * @param str String to measure
 * @return Length of string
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
 * @brief Copy string
 * @param dest Destination buffer
 * @param src Source string
 * @return Pointer to dest
 */
char *strcpy(char *dest, const char *src);

/**
 * @brief Copy memory
 * @param dest Destination
 * @param src Source
 * @param n Number of bytes
 * @return Pointer to dest
 */
void *memcpy(void *dest, const void *src, unsigned int n);

/**
 * @brief Set memory to value
 * @param s Pointer to memory
 * @param c Value to set
 * @param n Number of bytes
 * @return Pointer to s
 */
void *memset(void *s, int c, unsigned int n);

void itoa(uint32_t num, char *str, int base);

#endif /* INCLUDE_STRING_H */
