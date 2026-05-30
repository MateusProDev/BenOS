/* BenOS Linker Script */
/* Optimized for 32-bit protected mode */

ENTRY(_start)

SECTIONS
{
    /* Multiboot header must be in the first 8KB */
    . = 0x100000;
    
    /* Multiboot header section */
    .multiboot : {
        *(.multiboot)
    }
    
    /* Text section (code) */
    .text : {
        *(.text)
        *(.text.*)
    }
    
    /* Read-only data section */
    .rodata : ALIGN(4) {
        *(.rodata)
        *(.rodata.*)
    }
    
    /* Read-write data section (initialized) */
    .data : ALIGN(4) {
        *(.data)
        *(.data.*)
    }
    
    /* BSS section (uninitialized) */
    .bss : ALIGN(4) {
        *(COMMON)
        *(.bss)
        *(.bss.*)
    }
    
    /* End of kernel symbol */
    end = .;
    
    /* Discard sections we don't need */
    /DISCARD/ : {
        *(.comment)
        *(.eh_frame)
        *(.note.gnu.build-id)
    }
}
