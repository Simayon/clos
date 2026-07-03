#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/**
 * @brief Send a byte to an I/O port (implemented in io.s)
 * @param port The I/O port address
 * @param data The byte to send
 */
void outb(unsigned short port, unsigned char data);

#endif /* INCLUDE_IO_H */
