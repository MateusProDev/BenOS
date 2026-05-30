; BenOS Boot Assembly
; Multiboot header, protected mode setup, BGA initialization
; Optimized for performance and alignment

section .multiboot
align 4
multiboot_header:
    dd 0x1BADB002          ; Multiboot magic
    dd 0x00000000          ; Flags
    dd -(0x1BADB002 + 0x00000000) ; Checksum

section .text
global _start
global boot_main
extern kernel_main

_start:
    ; Save multiboot information
    push ebx
    push eax
    
    ; Call boot_main
    call boot_main
    
    ; If boot_main returns, halt
    cli
.halt_loop:
    hlt
    jmp .halt_loop

boot_main:
    ; Disable interrupts
    cli
    
    ; Setup stack (16 MB)
    mov esp, 0x1000000
    
    ; Enable A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al
    
    ; Load GDT
    lgdt [gdt_descriptor]
    
    ; Reload segment registers
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Jump to protected mode code
    jmp 0x08:protected_mode

protected_mode:
    ; Call kernel_main directly (BGA setup will be done in C)
    call kernel_main
    
    ; If kernel_main returns, halt
    cli
.kernel_halt:
    hlt
    jmp .kernel_halt

; GDT (Global Descriptor Table)
align 16
gdt:
    ; Null descriptor
    dd 0x00000000
    dd 0x00000000
    
    ; Code segment (32-bit, ring 0)
    dw 0xFFFF              ; Limit (0-15)
    dw 0x0000              ; Base (0-15)
    db 0x00                ; Base (16-23)
    db 0x9A                ; Access byte
    db 0xCF                ; Flags + Limit (16-19)
    db 0x00                ; Base (24-31)
    
    ; Data segment (32-bit, ring 0)
    dw 0xFFFF              ; Limit (0-15)
    dw 0x0000              ; Base (0-15)
    db 0x00                ; Base (16-23)
    db 0x92                ; Access byte
    db 0xCF                ; Flags + Limit (16-19)
    db 0x00                ; Base (24-31)

gdt_descriptor:
    dw gdt_descriptor - gdt - 1
    dd gdt
