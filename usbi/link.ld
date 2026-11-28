/* USBi application: lives at 0x08005000, after the launcher (0x08000000) and the adapter (0x08001000).
   The last 1 KB page (0x0800FC00) belongs to the saved mode and is kept out of this region. */
ENTRY(Reset_Handler)
MEMORY { FLASH (rx) : ORIGIN = 0x08005000, LENGTH = 0xAC00
         RAM (rwx)  : ORIGIN = 0x20000000, LENGTH = 20K }
_estack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
  .isr_vector : { . = ALIGN(4); KEEP(*(.isr_vector)) . = ALIGN(4); } > FLASH
  .text : { *(.text*) *(.rodata*) *(.glue_7*) . = ALIGN(4); } > FLASH
  _sidata = LOADADDR(.data);
  .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT> FLASH
  .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
  /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.init_array*) *(.fini_array*) *(.preinit_array*) }
}
