#!/bin/sh
set -e
CC=${CC:-clang}; LD=${LD:-ld.lld}; OBJCOPY=${OBJCOPY:-llvm-objcopy}
mkdir -p build
$CC --target=thumbv7m-none-eabi -mcpu=cortex-m3 -mthumb -Os -ffreestanding -fno-builtin -nostdlib -Wall -Wno-gnu-designator -c launcher.c -o build/launcher.o
$LD -T link.ld -o build/launcher.elf build/launcher.o
$OBJCOPY -O binary build/launcher.elf build/launcher.bin
llvm-size build/launcher.elf
