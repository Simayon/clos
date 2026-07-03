#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/**
 * @brief Send a byte to an I/O port (implemented in drivers/io.s)
 * @param port The I/O port address
 * @param data The byte to send
 */
void outb(unsigned short port, unsigned char data);

/**
 * @brief Read a byte from an I/O port (implemented in drivers/io.s)
 * @param port The I/O port address
 * @return The byte read from the port
 */
unsigned char inb(unsigned short port);

#endif /* INCLUDE_IO_H */
