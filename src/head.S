/* BenOS - 64-bit Kernel Entry Point
 * Minimal Assembly for boot and Stivale2 protocol
 * This is the only Assembly code in the kernel
 */

.section .stivale2hdr, "a"
.align 8

/* Stivale2 header structure */
.global stivale2_header
stivale2_header:
    .quad 0 /* entry_point (0 = use default) */
    .quad stack_top /* stack pointer */
    .quad 0 /* flags (0 = no special flags) */
    
    /* Framebuffer tag - request framebuffer from bootloader */
    .quad stivale2_tag_framebuffer
    .quad 0 /* next tag (0 = end) */
    .quad 0 /* framebuffer_width (0 = any) */
    .quad 0 /* framebuffer_height (0 = any) */
    .quad 32 /* framebuffer_bpp (32 bits) */

.align 8
stivale2_tag_framebuffer:
    .quad 0x506461d653432053 /* tag identifier */
    .quad 0 /* next */

.section .bss
.align 16
stack_bottom:
    .skip 16384 /* 16KB stack */
stack_top:

.section .text
.global _start
.type _start, @function

_start:
    /* Disable interrupts */
    cli
    
    /* Setup stack */
    mov $stack_top, %rsp
    
    /* Save Stivale2 structure pointer (passed in RDI) */
    mov %rdi, stivale2_struct_ptr
    
    /* Call C kernel main */
    call kernel_main
    
    /* If kernel_main returns, halt */
    cli
.halt_loop:
    hlt
    jmp .halt_loop

.section .data
.global stivale2_struct_ptr
stivale2_struct_ptr:
    .quad 0
