/* Linker script for BenOS 64-bit kernel */
/* Kernel base address in higher half */
ENTRY(_start)

SECTIONS
{
    /* Kernel starts at 2MB in higher half (0xFFFFFFFF80000000) */
    . = 0xFFFFFFFF80000000;

    /* Text section (code) */
    .text : ALIGN(4096) {
        *(.text)
        *(.text.*)
    }

    /* Read-only data section */
    .rodata : ALIGN(4096) {
        *(.rodata)
        *(.rodata.*)
    }

    /* Read-write data section (initialized) */
    .data : ALIGN(4096) {
        *(.data)
        *(.data.*)
    }

    /* BSS section (uninitialized) */
    .bss : ALIGN(4096) {
        *(COMMON)
        *(.bss)
        *(.bss.*)
    }

    /* Discard sections we don't need */
    /DISCARD/ : {
        *(.comment)
        *(.eh_frame)
        *(.note.gnu.build-id)
    }
}
