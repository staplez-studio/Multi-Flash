#!/bin/sh
set -e
CC=${CC:-clang}; LD=${LD:-ld.lld}; OBJCOPY=${OBJCOPY:-llvm-objcopy}
F="--target=thumbv7m-none-eabi -mcpu=cortex-m3 -mthumb -Os -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -Wall -Wno-gnu-designator -I."
for f in start main usb_proto oled; do $CC $F -c $f.c -o $f.o; done
$LD -T link.ld -o pj26_usb_adapter_app.elf start.o main.o usb_proto.o oled.o
$OBJCOPY -O binary pj26_usb_adapter_app.elf pj26_usb_adapter_app.bin
$OBJCOPY -O ihex pj26_usb_adapter_app.elf pj26_usb_adapter_app.hex
ls -l pj26_usb_adapter_app.bin
