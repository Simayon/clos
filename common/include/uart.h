#ifndef UART_H
#define UART_H

/**
 * @file uart.h
 * @brief UART driver for Raspberry Pi 4B (Mini UART)
 */

/**
 * @brief Initialize UART
 */
void uart_init(void);

/**
 * @brief Send a character via UART
 * @param c Character to send
 */
void uart_putc(char c);

/**
 * @brief Receive a character via UART
 * @return Received character
 */
char uart_getc(void);

/**
 * @brief Send a string via UART
 * @param str Null-terminated string
 */
void uart_puts(const char *str);

/**
 * @brief Print a hexadecimal number
 * @param n Number to print
 */
void uart_puthex(unsigned long n);

/**
 * @brief Print an unsigned decimal number
 * @param n Number to print
 */
void uart_putdec(unsigned long n);

#endif
