#!/usr/bin/env python3
import sys

if len(sys.argv) != 2:
    print("Usage: ./vaddr_calc.py 0xADDRESS")
    sys.exit(1)

vaddr = int(sys.argv[1], 16)

dir_index = (vaddr >> 22) & 0x3FF
table_index = (vaddr >> 12) & 0x3FF
offset = vaddr & 0xFFF

print(f"Virtual Address: 0x{vaddr:08X}")
print(f"  Directory Index: 0x{dir_index:03X} ({dir_index})")
print(f"  Table Index:     0x{table_index:03X} ({table_index})")
print(f"  Offset:          0x{offset:03X} ({offset})")

