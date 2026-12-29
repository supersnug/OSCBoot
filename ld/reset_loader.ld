/* STM32 keeps the legacy Application -> Recovery entry at 08020000.
   GD32 already enters Recovery at reset. Both run entirely from SRAM. */
ENTRY(Reset_Handler)
MEMORY {
    BOOT (rx) : ORIGIN = DEFINED(__openosc_gd32h737) ? 0x08000000 : 0x08020000, LENGTH = 128K
    EXTRA (rx) : ORIGIN = DEFINED(__openosc_gd32h737) ? 0x083a0000 : 0x08000000,
                 LENGTH = DEFINED(__openosc_gd32h737) ? 128K : 112K
    CODE (rwx) : ORIGIN = 0x24040000, LENGTH = 256K
    STAGING (rw) : ORIGIN = 0x24080000, LENGTH = 256K
    RAM (rw) : ORIGIN = 0x20000000, LENGTH = 0x1ff00
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
    .isr_vector : { KEEP(*(.isr_vector)) } > BOOT
    /* Stamped after linking. Outside the vector table copied to the STM32 reset alias. */
    .loader_integrity : {
        LONG(0); LONG(0); LONG(0); LONG(0); LONG(0); LONG(0); LONG(0); LONG(0);
    } > BOOT
    .loader_version : { KEEP(*(.loader_version)) } > BOOT
    .bootstrap : { KEEP(*(.bootstrap*)) . = ALIGN(4); } > BOOT
    .reset_alias : { KEEP(*(.reset_alias)) } > EXTRA
    .text : {
        _stext = .; *(.text*) KEEP(*(.init)) KEEP(*(.fini))
        . = ALIGN(4); _etext = .;
    } > CODE AT> BOOT
    _sitext = LOADADDR(.text);
    .loader_constants : {
        . = ALIGN(4); _sconstants = .; *(.rodata*)
        . = ALIGN(4);
        __preinit_array_start = .; KEEP(*(.preinit_array*)) __preinit_array_end = .;
        __init_array_start = .; KEEP(*(.init_array*)) __init_array_end = .;
        __fini_array_start = .; KEEP(*(.fini_array*)) __fini_array_end = .;
        . = ALIGN(4); _econstants = .;
    } > CODE AT> EXTRA
    _siconstants = LOADADDR(.loader_constants);
    .ARM.extab : { *(.ARM.extab*) } > CODE AT> EXTRA
    .ARM.exidx : { *(.ARM.exidx*) } > CODE AT> EXTRA
    .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT> EXTRA
    _sidata = LOADADDR(.data);
    .bss (NOLOAD) : { . = ALIGN(1024); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(8); _ebss = .; } > RAM
    .loader_staging (NOLOAD) : { KEEP(*(.loader_staging)) } > STAGING
    . = ALIGN(8); _end = .; PROVIDE(end = .);
    /DISCARD/ : { *(.comment) *(.note*) }
    ASSERT(_ebss + 98304 < _estack, "Insufficient Recovery stack")
    ASSERT(Bootstrap_Fault >= ORIGIN(BOOT) && Bootstrap_Fault < LOADADDR(.text), "Bad bootstrap")
    ASSERT(ADDR(.loader_integrity) == ORIGIN(BOOT) + 684, "Bad loader integrity record location")
    ASSERT(ADDR(.loader_version) == ADDR(.loader_integrity) + 32 && SIZEOF(.loader_version) == 32, "Bad loader version record")
    ASSERT(DEFINED(__openosc_gd32h737) || SIZEOF(.reset_alias) == 684, "Missing reset vectors")
}
