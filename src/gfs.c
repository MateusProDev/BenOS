/* BenOS - GFS (BenOS File System)
 * Simple sector-based file system with ATA PIO
 * Persistent storage on disk.img (10MB)
 */

#include "benos.h"

/* ATA PIO ports */
#define ATA_DATA_PORT      0x1F0
#define ATA_ERROR_PORT     0x1F1
#define ATA_SECTOR_COUNT   0x1F2
#define ATA_LBA_LOW        0x1F3
#define ATA_LBA_MID        0x1F4
#define ATA_LBA_HIGH       0x1F5
#define ATA_DRIVE_SELECT   0x1F6
#define ATA_COMMAND_PORT   0x1F7
#define ATA_STATUS_PORT    0x1F7

/* ATA commands */
#define ATA_CMD_READ_SECTOR  0x20
#define ATA_CMD_WRITE_SECTOR 0x30
#define ATA_CMD_FLUSH_CACHE  0xE7

/* ATA status bits */
#define ATA_STATUS_BSY  0x80
#define ATA_STATUS_DRQ  0x08
#define ATA_STATUS_ERR  0x01

/* Disk image module pointer (from Stivale2) */
static uint8_t* disk_image = NULL;
static uint32_t disk_size = 0;

/* GFS superblock (cached in RAM) */
static gfs_superblock_t gfs_superblock;

/* Wait for ATA device to be ready */
static void ata_wait_ready(void) {
    while (inb(ATA_STATUS_PORT) & ATA_STATUS_BSY);
}

/* Wait for ATA device to have data ready */
static void ata_wait_drq(void) {
    while (!(inb(ATA_STATUS_PORT) & ATA_STATUS_DRQ));
}

/* Read a sector from disk (using disk image module) */
static int gfs_read_sector(uint32_t sector, uint8_t* buffer) {
    /* If we have a disk image module, read from it */
    if (disk_image && (sector * GFS_SECTOR_SIZE) < disk_size) {
        uint8_t* sector_data = disk_image + (sector * GFS_SECTOR_SIZE);
        memcpy(buffer, sector_data, GFS_SECTOR_SIZE);
        return 0;
    }
    
    /* Otherwise, try ATA PIO (for real hardware) */
    ata_wait_ready();
    
    /* Send LBA address */
    outb(ATA_SECTOR_COUNT, 1);
    outb(ATA_LBA_LOW, sector & 0xFF);
    outb(ATA_LBA_MID, (sector >> 8) & 0xFF);
    outb(ATA_LBA_HIGH, (sector >> 16) & 0xFF);
    outb(ATA_DRIVE_SELECT, 0xE0 | ((sector >> 24) & 0x0F));
    
    /* Send read command */
    outb(ATA_COMMAND_PORT, ATA_CMD_READ_SECTOR);
    
    /* Wait for data ready */
    ata_wait_drq();
    
    /* Read sector data */
    for (int i = 0; i < GFS_SECTOR_SIZE / 2; i++) {
        uint16_t data = inw(ATA_DATA_PORT);
        buffer[i * 2] = data & 0xFF;
        buffer[i * 2 + 1] = (data >> 8) & 0xFF;
    }
    
    return 0;
}

/* Write a sector to disk (using disk image module) */
static int gfs_write_sector(uint32_t sector, const uint8_t* buffer) {
    /* If we have a disk image module, write to it */
    if (disk_image && (sector * GFS_SECTOR_SIZE) < disk_size) {
        uint8_t* sector_data = disk_image + (sector * GFS_SECTOR_SIZE);
        memcpy(sector_data, buffer, GFS_SECTOR_SIZE);
        return 0;
    }
    
    /* Otherwise, try ATA PIO (for real hardware) */
    ata_wait_ready();
    
    /* Send LBA address */
    outb(ATA_SECTOR_COUNT, 1);
    outb(ATA_LBA_LOW, sector & 0xFF);
    outb(ATA_LBA_MID, (sector >> 8) & 0xFF);
    outb(ATA_LBA_HIGH, (sector >> 16) & 0xFF);
    outb(ATA_DRIVE_SELECT, 0xE0 | ((sector >> 24) & 0x0F));
    
    /* Send write command */
    outb(ATA_COMMAND_PORT, ATA_CMD_WRITE_SECTOR);
    
    /* Wait for data ready */
    ata_wait_drq();
    
    /* Write sector data */
    for (int i = 0; i < GFS_SECTOR_SIZE / 2; i++) {
        uint16_t data = buffer[i * 2] | (buffer[i * 2 + 1] << 8);
        outw(ATA_DATA_PORT, data);
    }
    
    /* Flush cache */
    outb(ATA_COMMAND_PORT, ATA_CMD_FLUSH_CACHE);
    ata_wait_ready();
    
    return 0;
}

/* Initialize GFS file system */
void gfs_init(void) {
    /* Read superblock from sector 1 */
    gfs_read_sector(1, (uint8_t*)&gfs_superblock);
    
    /* Check if superblock is valid (simple check) */
    if (gfs_superblock.files[0].used == 0xFF) {
        /* Invalid or unformatted, format disk */
        gfs_format_disk();
    }
}

/* Format disk (initialize GFS) */
int gfs_format_disk(void) {
    /* Clear superblock */
    memset(&gfs_superblock, 0, sizeof(gfs_superblock_t));
    
    /* Mark all file entries as unused */
    for (int i = 0; i < GFS_MAX_FILES; i++) {
        gfs_superblock.files[i].used = 0;
    }
    
    /* Write superblock to disk */
    gfs_write_sector(1, (uint8_t*)&gfs_superblock);
    
    return 0;
}

/* List all files in the file system */
int gfs_list_files(void) {
    int count = 0;
    
    for (int i = 0; i < GFS_MAX_FILES; i++) {
        if (gfs_superblock.files[i].used) {
            count++;
        }
    }
    
    return count;
}

/* Get file entry by index */
gfs_file_entry_t* gfs_get_file(int index) {
    if (index < 0 || index >= GFS_MAX_FILES) return NULL;
    if (!gfs_superblock.files[index].used) return NULL;
    return &gfs_superblock.files[index];
}

/* Find file by name */
int gfs_find_file(const char* filename) {
    for (int i = 0; i < GFS_MAX_FILES; i++) {
        if (gfs_superblock.files[i].used) {
            if (memcmp(gfs_superblock.files[i].filename, filename, 
                      strlen(filename)) == 0) {
                return i;
            }
        }
    }
    return -1;
}

/* Create a new file */
int gfs_create_file(const char* filename, const char* data, uint32_t size) {
    /* Check if file already exists */
    if (gfs_find_file(filename) >= 0) {
        return -1; /* File already exists */
    }
    
    /* Find free entry */
    int free_entry = -1;
    for (int i = 0; i < GFS_MAX_FILES; i++) {
        if (!gfs_superblock.files[i].used) {
            free_entry = i;
            break;
        }
    }
    
    if (free_entry < 0) {
        return -2; /* No free entries */
    }
    
    /* Calculate required sectors */
    uint32_t sectors_needed = (size + GFS_SECTOR_SIZE - 1) / GFS_SECTOR_SIZE;
    
    /* Find free sectors (start from sector 2, after superblock) */
    uint32_t start_sector = 2;
    for (int i = 0; i < GFS_MAX_FILES; i++) {
        if (gfs_superblock.files[i].used) {
            uint32_t file_end = gfs_superblock.files[i].start_sector + 
                               (gfs_superblock.files[i].size + GFS_SECTOR_SIZE - 1) / GFS_SECTOR_SIZE;
            if (file_end >= start_sector) {
                start_sector = file_end + 1;
            }
        }
    }
    
    /* Fill file entry */
    gfs_file_entry_t* entry = &gfs_superblock.files[free_entry];
    memset(entry->filename, 0, GFS_FILENAME_LEN);
    memcpy(entry->filename, filename, strlen(filename));
    entry->start_sector = start_sector;
    entry->size = size;
    entry->used = 1;
    
    /* Write file data to disk */
    for (uint32_t i = 0; i < sectors_needed; i++) {
        uint32_t sector = start_sector + i;
        uint32_t offset = i * GFS_SECTOR_SIZE;
        uint32_t bytes_to_write = GFS_SECTOR_SIZE;
        
        if (offset + bytes_to_write > size) {
            bytes_to_write = size - offset;
        }
        
        uint8_t sector_buffer[GFS_SECTOR_SIZE];
        memset(sector_buffer, 0, GFS_SECTOR_SIZE);
        memcpy(sector_buffer, data + offset, bytes_to_write);
        
        gfs_write_sector(sector, sector_buffer);
    }
    
    /* Write superblock to disk */
    gfs_write_sector(1, (uint8_t*)&gfs_superblock);
    
    return 0;
}

/* Read a file */
int gfs_read_file(const char* filename, char* buffer, uint32_t max_size) {
    int index = gfs_find_file(filename);
    if (index < 0) {
        return -1; /* File not found */
    }
    
    gfs_file_entry_t* entry = &gfs_superblock.files[index];
    
    /* Calculate sectors to read */
    uint32_t sectors_to_read = (entry->size + GFS_SECTOR_SIZE - 1) / GFS_SECTOR_SIZE;
    
    /* Read file data from disk */
    for (uint32_t i = 0; i < sectors_to_read; i++) {
        uint32_t sector = entry->start_sector + i;
        uint32_t offset = i * GFS_SECTOR_SIZE;
        uint32_t bytes_to_read = GFS_SECTOR_SIZE;
        
        if (offset + bytes_to_read > entry->size) {
            bytes_to_read = entry->size - offset;
        }
        
        if (offset >= max_size) break;
        
        uint8_t sector_buffer[GFS_SECTOR_SIZE];
        gfs_read_sector(sector, sector_buffer);
        
        if (offset + bytes_to_read > max_size) {
            bytes_to_read = max_size - offset;
        }
        
        memcpy(buffer + offset, sector_buffer, bytes_to_read);
    }
    
    return entry->size;
}

/* Delete a file */
int gfs_delete_file(const char* filename) {
    int index = gfs_find_file(filename);
    if (index < 0) {
        return -1; /* File not found */
    }
    
    /* Mark entry as unused */
    gfs_superblock.files[index].used = 0;
    
    /* Write superblock to disk */
    gfs_write_sector(1, (uint8_t*)&gfs_superblock);
    
    return 0;
}

/* Set disk image module pointer (called from main.c) */
void gfs_set_disk_image(uint8_t* image, uint32_t size) {
    disk_image = image;
    disk_size = size;
}
