# Makefile for BenOS 64-bit Operating System
# Compiles kernel and creates bootable ISO with Limine bootloader

CC = gcc
AS = nasm
LD = ld

# Compiler flags for 64-bit freestanding kernel
CFLAGS = -m64 -ffreestanding -nostdlib -nostartfiles -mcmodel=large \
         -fno-stack-protector -fno-pie -no-pie -Wall -Wextra -O2 \
         -Iinclude

# Assembler flags
ASFLAGS = -f elf64

# Linker flags
LDFLAGS = -T linker.ld -nostdlib

# Source files
ASM_SRC = src/head.S
C_SRC = src/main.c src/graphics.c src/keyboard.c src/mouse.c src/gfs.c src/zerotrace.c src/anonymity.c src/crypto.c src/network.c src/dhcp.c src/dns.c src/http.c src/socks5.c src/virtio.c src/malloc.c src/terminal.c src/netconfig.c src/browser.c

# Object files
ASM_OBJ = $(ASM_SRC:.S=.o)
C_OBJ = $(C_SRC:.c=.o)

# Kernel executable
KERNEL = benos.elf

# ISO image
ISO = benos.iso

# Limine bootloader files
LIMINE_VERSION = 5.x
LIMINE_DIR = limine

# Default target
.PHONY: all
all: $(ISO)

# Download Limine bootloader
$(LIMINE_DIR):
	@echo "Downloading Limine bootloader..."
	@mkdir -p $(LIMINE_DIR)
	@curl -L https://github.com/limine-bootloader/limine/releases/download/v5.2024.10.30/limine-5.2024.10.30-binary.zip -o limine.zip
	@unzip -o limine.zip -d $(LIMINE_DIR)
	@rm limine.zip

# Create disk image (10MB)
disk.img:
	@echo "Creating 10MB disk image..."
	@dd if=/dev/zero of=disk.img bs=1M count=10 2>/dev/null || \
	 (fsutil file createnew disk.img 10485760 && echo "Created disk.img on Windows")

# Compile assembly files
%.o: %.S
	@echo "Assembling $<..."
	$(AS) $(ASFLAGS) $< -o $@

# Compile C files
%.o: %.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Link kernel
$(KERNEL): $(ASM_OBJ) $(C_OBJ) linker.ld
	@echo "Linking kernel..."
	$(LD) $(LDFLAGS) $(ASM_OBJ) $(C_OBJ) -o $@

# Create ISO image
$(ISO): $(KERNEL) limine.cfg disk.img $(LIMINE_DIR)
	@echo "Creating ISO image..."
	@mkdir -p iso_root
	@cp $(KERNEL) iso_root/
	@cp limine.cfg iso_root/
	@cp disk.img iso_root/
	@cp $(LIMINE_DIR)/limine.sys iso_root/
	@cp $(LIMINE_DIR)/limine-cd.bin iso_root/
	@cp $(LIMINE_DIR)/limine-cd-efi.bin iso_root/
	@xorriso -as mkisofs -b limine-cd.bin \
	         -no-emul-boot -boot-load-size 4 \
	         -boot-info-table --efi-boot limine-cd-efi.bin \
	         -efi-boot-table --protective-msdos-label \
	         -o $(ISO) iso_root
	@$(LIMINE_DIR)/limine-deploy $(ISO)
	@echo "ISO created: $(ISO)"

# Run in QEMU
.PHONY: run
run: $(ISO)
	@echo "Running BenOS in QEMU..."
	qemu-system-x86_64 -cdrom $(ISO) -m 512M -serial stdint -vga virtio -netdev user,id=net0 -device virtio-net-pci,netdev=net0

# Clean build artifacts
.PHONY: clean
clean:
	@echo "Cleaning build artifacts..."
	@rm -f $(ASM_OBJ) $(C_OBJ) $(KERNEL) $(ISO) disk.img
	@rm -rf iso_root

# Clean everything including Limine
.PHONY: distclean
distclean: clean
	@rm -rf $(LIMINE_DIR)

# Rebuild everything
.PHONY: rebuild
rebuild: distclean all
