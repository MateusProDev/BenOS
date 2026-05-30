# BenOS Makefile
# Optimized for performance with alignment flags
CC = gcc
AS = nasm
LD = ld

# Compiler flags for 32-bit freestanding kernel with optimizations
CFLAGS = -m32 -ffreestanding -nostdlib -nostartfiles -Wall -Wextra -O2 -Iinclude -falign-loops=16 -falign-jumps=16 -falign-functions=16

# Assembler flags
ASFLAGS = -f elf32

# Linker flags
LDFLAGS = -m elf_i386 -T linker.ld

# Source files
ASM_SRC = boot.asm
C_SRC = kernel.c graphics.c keyboard.c mouse.c gfs.c util.c

# Object files
ASM_OBJ = $(ASM_SRC:.asm=.o)
C_OBJ = $(C_SRC:.c=.o)

# Kernel executable
KERNEL = benos.elf
ISO = benos.iso

# Default target
all: $(KERNEL) $(ISO)

# Compile assembly files
%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

# Compile C files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Link kernel
$(KERNEL): $(ASM_OBJ) $(C_OBJ)
	$(LD) $(LDFLAGS) -o $@ $^

# Create ISO image with GRUB
$(ISO): $(KERNEL) grub.cfg
	@echo "Creating ISO image with GRUB..."
	@rm -rf iso_root
	@mkdir -p iso_root/boot/grub
	@cp $(KERNEL) iso_root/boot/
	@cp grub.cfg iso_root/boot/grub/
	@grub-mkrescue -o $(ISO) iso_root 2>/dev/null || xorriso -as mkisofs -R -b boot/grub/i386-pc/core.img -no-emul-boot -boot-load-size 4 -boot-info-table --grub2-boot-info -o $(ISO) iso_root
	@echo "ISO created: $(ISO)"

# Run in QEMU with kernel directly
run-kernel: $(KERNEL)
	qemu-system-x86_64 -kernel $(KERNEL) -vga std -m 2G

# Run in QEMU with ISO
run: $(ISO)
	qemu-system-x86_64 -cdrom $(ISO) -vga std -m 2G

# Clean build artifacts
clean:
	rm -f $(ASM_OBJ) $(C_OBJ) $(KERNEL)

.PHONY: all run clean
