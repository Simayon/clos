#!/bin/bash

echo "Loader Setup"
nasm -f elf32 loader.s

echo "Linking Kernel"
ld -T link.ld -melf_i386 loader.o -o kernel.elf

echo "Making Iso"
genisoimage -R -b boot/grub/eltorito.img -no-emul-boot -boot-load-size 4 -A clos -input-charset utf8 -quiet -boot-info-table -o clos.iso iso

sh qemu.sh
