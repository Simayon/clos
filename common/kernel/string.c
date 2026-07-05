#include "string.h"
#include "types.h"

/**
 * @brief Calculate string length
 */
unsigned int strlen(const char *str) {
    unsigned int len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

/**
 * @brief Compare two strings
 */
int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

/**
 * @brief Copy string
 */
char *strcpy(char *dest, const char *src) {
    char *original_dest = dest;
    while (*src) {
        *dest++ = *src++;
    }
    *dest = '\0';
    return original_dest;
}

/**
 * @brief Copy memory
 */
void *memcpy(void *dest, const void *src, unsigned int n) {
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    while (n--) {
        *d++ = *s++;
    }
    return dest;
}

/**
 * @brief Set memory to value
 */
void *memset(void *s, int c, unsigned int n) {
    unsigned char *p = (unsigned char *)s;
    while (n--) {
        *p++ = (unsigned char)c;
    }
    return s;
}

void itoa(uint32_t num, char *str, int base) {
      int i = 0;

      if (num == 0) {
          str[i++] = '0';
          str[i] = '\0';
          return;
      }

      while (num != 0) {
          int rem = num % base;
          str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
          num = num / base;
      }
      str[i] = '\0';

      // Reverse the string
      int start = 0;
      int end = i - 1;
      while (start < end) {
          char temp = str[start];
          str[start] = str[end];
          str[end] = temp;
          start++;
          end--;
      }
  }
