#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/**
 * @file io.h
 * @brief Raw x86 port I/O (implemented in arch/x86/drivers/io.s)
 */

/**
 * @brief Send a byte to an I/O port
 * @param port The I/O port address
 * @param data The byte to send
 */
void outb(unsigned short port, unsigned char data);

/**
 * @brief Read a byte from an I/O port
 * @param port The I/O port address
 * @return The byte read from the port
 */
unsigned char inb(unsigned short port);

#endif /* INCLUDE_IO_H */
