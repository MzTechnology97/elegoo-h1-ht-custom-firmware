ENTRY(Boot_Handler)
MEMORY {
    BOOT (rx)   : ORIGIN = 0x08008000, LENGTH = 2K
    FLASH (rx)  : ORIGIN = 0x08008800, LENGTH = 250K
    SETTINGS (r) : ORIGIN = 0x08047000, LENGTH = 4K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}
_stack_top = ORIGIN(RAM) + LENGTH(RAM) - 8;
_settings_start = ORIGIN(SETTINGS);
/* Only the first 256 KB of the GD32F303 flash reads with zero wait states. */
_fast_flash_end = 0x08040000;

SECTIONS {
    /* Updates over UART replace everything except this page. It must not reference other sections. */
    .boot : {
        KEEP(*(.boot_vectors))
        *boot.o(.text* .rodata*)
        FILL(0xffffffff)
        . = LENGTH(BOOT) - 1;
        BYTE(0xff)
    } > BOOT
    .vectors : { _vectors = .; KEEP(*(.vectors)) } > FLASH
    .text : {
        *(.text*)
        _code_end = .;
        /* Constant data may extend past the fast area; it is read at a lower speed. */
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH
    .data : {
        _data_start = .;
        *(.data*)
        . = ALIGN(4);
        _data_end = .;
    } > RAM AT> FLASH
    _data_load = LOADADDR(.data);
    .bss (NOLOAD) : {
        _bss_start = .;
        *(.bss*) *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > RAM
    /* Guard words between the fixed data and the downward-growing stack. */
    .stack_guard (NOLOAD) : {
        _stack_guard_start = .;
        . += 32;
        _stack_guard_end = .;
    } > RAM
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) }
}
ASSERT(_stack_guard_end + 4096 <= _stack_top, "Insufficient stack space")
ASSERT(_code_end <= _fast_flash_end, "Code extends past the 256 KB zero-wait flash area")
ASSERT(ORIGIN(FLASH) == 0x08008800, "update_image.hpp and package.py use this application address")
ASSERT(ORIGIN(FLASH) + LENGTH(FLASH) == ORIGIN(SETTINGS), "Unexpected journal location")

