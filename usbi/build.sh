#!/bin/sh
# Builds the USBi application at 0x08005000 (clang + lld, no libc).
set -e
CC=${CC:-clang}; LD=${LD:-ld.lld}; OBJCOPY=${OBJCOPY:-llvm-objcopy}
LOG=${LOG:-0}; LOGUART=${LOGUART:-1}
B=build; mkdir -p $B
DRV=Drivers/STM32F1xx_HAL_Driver; USB=Middlewares/ST/STM32_USB_Device_Library/Core
F="--target=thumbv7m-none-eabi -mcpu=cortex-m3 -mthumb -Os -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -ffunction-sections -fdata-sections -std=gnu11 -w"
D="-DUSE_HAL_DRIVER -DSTM32F103xB -DUSBI_LOG=$LOG -DUSBI_LOG_UART=$LOGUART -DUSBI_BOARD_PJ26=1 -DDUAL_FIRMWARE=1 -DUSER_VECT_TAB_ADDRESS -DVECT_TAB_OFFSET=0x5000U"
I="-ICore/Inc -IUSBi -I../common -I../common/include -I$DRV/Inc -IDrivers/CMSIS/Device/ST/STM32F1xx/Include -IDrivers/CMSIS/Include -I$USB/Inc"
SRC="Core/Src/main.c Core/Src/stm32f1xx_it.c Core/Src/usbd_conf.c USBi/usbi_proto.c USBi/usbi_hw.c USBi/usbd_usbi.c USBi/usbi_desc.c USBi/usbi_stats.c USBi/oled_hw.c USBi/oled.c USBi/ui_format.c USBi/ui.c Drivers/CMSIS/Device/ST/STM32F1xx/Source/system_stm32f1xx.c $DRV/Src/stm32f1xx_hal.c $DRV/Src/stm32f1xx_hal_cortex.c $DRV/Src/stm32f1xx_hal_rcc.c $DRV/Src/stm32f1xx_hal_rcc_ex.c $DRV/Src/stm32f1xx_hal_gpio.c $DRV/Src/stm32f1xx_hal_gpio_ex.c $DRV/Src/stm32f1xx_hal_pcd.c $DRV/Src/stm32f1xx_hal_pcd_ex.c $DRV/Src/stm32f1xx_ll_usb.c $DRV/Src/stm32f1xx_hal_flash.c $DRV/Src/stm32f1xx_hal_flash_ex.c $USB/Src/usbd_core.c $USB/Src/usbd_ctlreq.c $USB/Src/usbd_ioreq.c ../common/rt.c"
OBJS=""
for s in $SRC; do o=$B/$(echo $s | tr '/.' '__').o; $CC $F $D $I -c $s -o $o; OBJS="$OBJS $o"; done
$CC $F -x assembler-with-cpp -c Drivers/CMSIS/Device/ST/STM32F1xx/Source/startup_stm32f103xb.s -o $B/startup.o
$LD -T link.ld --gc-sections -Map=$B/usbi.map -o $B/usbi.elf $B/startup.o $OBJS
$OBJCOPY -O binary $B/usbi.elf $B/usbi.bin
llvm-size $B/usbi.elf
