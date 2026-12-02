#!/bin/bash
set -e
cd "$(dirname "$0")"
test -x ./build/mkimage -a ./build/mkimage -nt ./mkimage.c || gcc -O2 -o ./build/mkimage ./mkimage.c
./build/mkimage ./build/Main ./build/image.elf
exec qemu-system-arm -M raspi2b -kernel ./build/image.elf \
  -serial stdio \
  -semihosting-config enable=on,target=native \
  -usb -device usb-kbd -device usb-mouse \
  -drive file=./build/disk.img,format=raw,if=sd
  
  
