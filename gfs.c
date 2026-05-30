// BenOS GFS (Genesis File System) Driver
// Optimized LBA28 PIO implementation
#include "benos.h"

// GFS superblock (in-memory)
static gfs_superblock_t gfs_superblock;

// Initialize GFS filesystem
void init_gfs(void) {
    // Read superblock from sector 0
    uint8_t buffer[GFS_SECTOR_SIZE];
    
    // Read sector 0 (superblock)
    // For now, we'll initialize a fresh filesystem
    gfs_superblock.magic = 0x47465300; // "GFS\0"
    gfs_superblock.total_sectors = 2048; // 1 MB
    gfs_superblock.used_sectors = 1; // Superblock
    gfs_superblock.file_count = 0;
    
    // Clear file entries
    memset(gfs_superblock.files, 0, sizeof(gfs_superblock.files));
}

// Read sector from disk (LBA28 PIO)
static void ata_read_sector(uint32_t lba, uint8_t* buffer) {
    // Disable interrupts during disk access
    __asm__ volatile("cli");
    
    // Select drive (master)
    outb(ATA_PRIMARY_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
    
    // Send sector count
    outb(ATA_PRIMARY_SECTOR_COUNT, 1);
    
    // Send LBA
    outb(ATA_PRIMARY_LBA_LOW, lba & 0xFF);
    outb(ATA_PRIMARY_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_PRIMARY_LBA_HIGH, (lba >> 16) & 0xFF);
    
    // Send READ command
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_READ);
    
    // Wait for BSY flag to clear
    while (inb(ATA_PRIMARY_STATUS) & 0x80);
    
    // Wait for DRQ flag to set
    while (!(inb(ATA_PRIMARY_STATUS) & 0x08));
    
    // Read sector data (optimized with rep insw)
    uint16_t* dest = (uint16_t*)buffer;
    uint32_t count = GFS_SECTOR_SIZE / 2;
    
    __asm__ volatile(
        "rep insw"
        : "=D"(dest), "=c"(count)
        : "d"(ATA_PRIMARY_DATA), "D"(dest), "c"(count)
        : "memory"
    );
    
    // Re-enable interrupts
    __asm__ volatile("sti");
}

// Write sector to disk (LBA28 PIO)
static void ata_write_sector(uint32_t lba, const uint8_t* buffer) {
    // Disable interrupts during disk access
    __asm__ volatile("cli");
    
    // Select drive (master)
    outb(ATA_PRIMARY_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
    
    // Send sector count
    outb(ATA_PRIMARY_SECTOR_COUNT, 1);
    
    // Send LBA
    outb(ATA_PRIMARY_LBA_LOW, lba & 0xFF);
    outb(ATA_PRIMARY_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_PRIMARY_LBA_HIGH, (lba >> 16) & 0xFF);
    
    // Send WRITE command
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_WRITE);
    
    // Wait for BSY flag to clear
    while (inb(ATA_PRIMARY_STATUS) & 0x80);
    
    // Wait for DRQ flag to set
    while (!(inb(ATA_PRIMARY_STATUS) & 0x08));
    
    // Write sector data (optimized with rep outsw)
    const uint16_t* src = (const uint16_t*)buffer;
    uint32_t count = GFS_SECTOR_SIZE / 2;
    
    __asm__ volatile(
        "rep outsw"
        : "=S"(src), "=c"(count)
        : "d"(ATA_PRIMARY_DATA), "S"(src), "c"(count)
        : "memory"
    );
    
    // Re-enable interrupts
    __asm__ volatile("sti");
}

// Read file from GFS
int gfs_read_file(const char* filename, uint8_t* buffer, uint32_t max_size) {
    // Search for file
    uint32_t i = GFS_MAX_FILES;
    while (i--) {
        if (strcmp(gfs_superblock.files[i].name, filename) == 0) {
            // File found
            uint32_t file_size = gfs_superblock.files[i].size;
            uint32_t start_sector = gfs_superblock.files[i].start_sector;
            
            // Clamp to max size
            if (file_size > max_size) {
                file_size = max_size;
            }
            
            // Read sectors
            uint32_t sector_count = (file_size + GFS_SECTOR_SIZE - 1) / GFS_SECTOR_SIZE;
            uint32_t j = sector_count;
            while (j--) {
                ata_read_sector(start_sector + j, buffer + j * GFS_SECTOR_SIZE);
            }
            
            return file_size;
        }
    }
    
    return -1; // File not found
}

// Write file to GFS
int gfs_write_file(const char* filename, const uint8_t* data, uint32_t size) {
    // Check if file already exists
    uint32_t existing_index = GFS_MAX_FILES;
    uint32_t i = GFS_MAX_FILES;
    while (i--) {
        if (strcmp(gfs_superblock.files[i].name, filename) == 0) {
            existing_index = i;
            break;
        }
    }
    
    // Check if we have enough space
    uint32_t sector_count = (size + GFS_SECTOR_SIZE - 1) / GFS_SECTOR_SIZE;
    if (gfs_superblock.used_sectors + sector_count > gfs_superblock.total_sectors) {
        return -1; // Not enough space
    }
    
    // Find free slot
    uint32_t slot = existing_index;
    if (slot == GFS_MAX_FILES) {
        // Find empty slot
        i = GFS_MAX_FILES;
        while (i--) {
            if (gfs_superblock.files[i].name[0] == '\0') {
                slot = i;
                break;
            }
        }
    }
    
    if (slot == GFS_MAX_FILES) {
        return -1; // No free slots
    }
    
    // Allocate sectors
    uint32_t start_sector = gfs_superblock.used_sectors;
    gfs_superblock.used_sectors += sector_count;
    
    // Write sectors
    i = sector_count;
    while (i--) {
        ata_write_sector(start_sector + i, data + i * GFS_SECTOR_SIZE);
    }
    
    // Update file entry
    strcpy(gfs_superblock.files[slot].name, filename);
    gfs_superblock.files[slot].size = size;
    gfs_superblock.files[slot].start_sector = start_sector;
    gfs_superblock.files[slot].is_directory = 0;
    
    // Update file count
    if (existing_index == GFS_MAX_FILES) {
        gfs_superblock.file_count++;
    }
    
    return size;
}

// Delete file from GFS
int gfs_delete_file(const char* filename) {
    // Search for file
    uint32_t i = GFS_MAX_FILES;
    while (i--) {
        if (strcmp(gfs_superblock.files[i].name, filename) == 0) {
            // Free sectors
            uint32_t sector_count = (gfs_superblock.files[i].size + GFS_SECTOR_SIZE - 1) / GFS_SECTOR_SIZE;
            
            // Note: In a real filesystem, we would mark these sectors as free
            // For simplicity, we just clear the file entry
            
            // Clear file entry
            memset(gfs_superblock.files[i].name, 0, GFS_MAX_FILENAME);
            gfs_superblock.files[i].size = 0;
            gfs_superblock.files[i].start_sector = 0;
            gfs_superblock.files[i].is_directory = 0;
            
            gfs_superblock.file_count--;
            
            return 0;
        }
    }
    
    return -1; // File not found
}

// List files in GFS
int gfs_list_files(gfs_file_entry_t* entries, uint32_t max_entries) {
    uint32_t count = 0;
    
    uint32_t i = GFS_MAX_FILES;
    while (i--) {
        if (gfs_superblock.files[i].name[0] != '\0') {
            if (count < max_entries) {
                entries[count] = gfs_superblock.files[i];
                count++;
            }
        }
    }
    
    return count;
}
