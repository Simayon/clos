#ifndef __TYPE_H__
#define __TYPE_H__

/**
 * @file types.h
 * @brief Fixed-width integer typedefs
 *
 * There is no libc in this freestanding kernel, so the usual <stdint.h>
 * widths are defined here instead.
 */

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;

#endif
