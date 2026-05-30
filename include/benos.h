#ifndef BENOS_H
#define BENOS_H

#include <stdint.h>

// Multiboot header magic
#define MULTIBOOT_HEADER_MAGIC 0x1BADB002
#define MULTIBOOT_HEADER_FLAGS 0
#define MULTIBOOT_HEADER_CHECKSUM -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS)

// BGA (Bochs Graphics Adapter) ports
#define BGA_INDEX_PORT 0x01CE
#define BGA_DATA_PORT 0x01CF
#define BGA_ID 0x00
#define BGA_XRES 0x01
#define BGA_YRES 0x02
#define BGA_BPP 0x03
#define BGA_ENABLE 0x04
#define BGA_BANK 0x05
#define BGA_VIRT_WIDTH 0x06
#define BGA_VIRT_HEIGHT 0x07
#define BGA_X_OFFSET 0x08
#define BGA_Y_OFFSET 0x09
#define BGA_VBE_IF 0x0A

// Screen configuration
#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768
#define SCREEN_BPP 32
#define SCREEN_PITCH (SCREEN_WIDTH * (SCREEN_BPP / 8))
#define SCREEN_SIZE (SCREEN_PITCH * SCREEN_HEIGHT)

// Framebuffer address (QEMU BGA)
#define FRAMEBUFFER_ADDRESS 0xFD000000

// Double buffer size (3 MB)
#define DOUBLE_BUFFER_SIZE (3 * 1024 * 1024)

// PS/2 ports
#define PS2_DATA_PORT 0x60
#define PS2_STATUS_PORT 0x64
#define PS2_COMMAND_PORT 0x64

// CMOS ports
#define CMOS_ADDRESS_PORT 0x70
#define CMOS_DATA_PORT 0x71

// ATA ports
#define ATA_PRIMARY_DATA 0x1F0
#define ATA_PRIMARY_ERROR 0x1F1
#define ATA_PRIMARY_SECTOR_COUNT 0x1F2
#define ATA_PRIMARY_LBA_LOW 0x1F3
#define ATA_PRIMARY_LBA_MID 0x1F4
#define ATA_PRIMARY_LBA_HIGH 0x1F5
#define ATA_PRIMARY_DRIVE 0x1F6
#define ATA_PRIMARY_COMMAND 0x1F7
#define ATA_PRIMARY_STATUS 0x1F7

// ATA commands
#define ATA_CMD_READ 0x20
#define ATA_CMD_WRITE 0x30

// GFS filesystem constants
#define GFS_SECTOR_SIZE 512
#define GFS_MAX_FILES 64
#define GFS_MAX_FILENAME 32
#define GFS_MAX_FILE_SIZE (1024 * 1024) // 1 MB

// Optimized color structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    uint8_t b;
    uint8_t g;
    uint8_t r;
    uint8_t a;
} color_t;

// Optimized point structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    int32_t x;
    int32_t y;
} point_t;

// Optimized rectangle structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} rect_t;

// Optimized mouse packet structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    uint8_t buttons;
    int8_t x_delta;
    int8_t y_delta;
} mouse_packet_t;

// Optimized GFS file entry structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    char name[GFS_MAX_FILENAME];
    uint32_t size;
    uint32_t start_sector;
    uint8_t is_directory;
    uint8_t reserved[3];
} gfs_file_entry_t;

// Optimized GFS superblock structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    uint32_t magic;
    uint32_t total_sectors;
    uint32_t used_sectors;
    uint32_t file_count;
    gfs_file_entry_t files[GFS_MAX_FILES];
} gfs_superblock_t;

// Optimized time structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t day;
    uint8_t month;
    uint16_t year;
} time_t;

// Optimized window structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    rect_t rect;
    color_t bg_color;
    color_t border_color;
    uint8_t is_visible;
    uint8_t is_active;
    uint8_t reserved[2];
} window_t;

// Optimized app structure (packed, 4-byte aligned)
typedef struct __attribute__((packed, aligned(4))) {
    uint32_t type;
    window_t window;
    uint8_t is_running;
    uint8_t reserved[3];
} app_t;

// App types
#define APP_TYPE_NONE 0
#define APP_TYPE_FILE_EXPLORER 1
#define APP_TYPE_TEXT_EDITOR 2
#define APP_TYPE_PAINT 3

// Double buffer (16-byte aligned for SIMD)
extern uint8_t double_buffer[DOUBLE_BUFFER_SIZE] __attribute__((aligned(16)));

// Global variables
extern uint32_t* framebuffer;
extern uint32_t framebuffer_pitch;
extern uint32_t framebuffer_width;
extern uint32_t framebuffer_height;
extern uint32_t framebuffer_bpp;

// Mouse state
extern point_t mouse_pos;
extern uint8_t mouse_buttons;

// Keyboard state
extern uint8_t keyboard_state[128];

// Current time
extern time_t current_time;

// Function prototypes
void boot_main(void);
void kernel_main(void);

// Graphics functions
void init_graphics(void);
void set_resolution(uint16_t width, uint16_t height, uint16_t bpp);
void flip_buffer(void);
static inline void put_pixel(int32_t x, int32_t y, color_t color);
static inline color_t get_pixel(int32_t x, int32_t y);
void draw_rect(rect_t rect, color_t color);
void draw_rounded_rect(rect_t rect, color_t color, uint32_t radius);
void draw_circle(int32_t x, int32_t y, uint32_t radius, color_t color);
void draw_line(point_t start, point_t end, color_t color);
void draw_text(int32_t x, int32_t y, const char* text, color_t color);
void clear_screen(color_t color);

// GFS functions
void init_gfs(void);
int gfs_read_file(const char* filename, uint8_t* buffer, uint32_t max_size);
int gfs_write_file(const char* filename, const uint8_t* data, uint32_t size);
int gfs_delete_file(const char* filename);
int gfs_list_files(gfs_file_entry_t* entries, uint32_t max_entries);

// Keyboard functions
void init_keyboard(void);
uint8_t keyboard_read_key(void);
void keyboard_update_state(void);

// Mouse functions
void init_mouse(void);
void mouse_update(void);
point_t mouse_get_position(void);
uint8_t mouse_get_buttons(void);

// RTC functions
void init_rtc(void);
time_t rtc_get_time(void);

// App functions
void init_apps(void);
void run_file_explorer(void);
void run_text_editor(void);
void run_paint(void);

// Utility functions
static inline uint8_t inb(uint16_t port);
static inline void outb(uint16_t port, uint8_t data);
static inline uint16_t inw(uint16_t port);
static inline void outw(uint16_t port, uint16_t data);
void memcpy(void* dest, const void* src, uint32_t count);
void memset(void* dest, uint8_t value, uint32_t count);
uint32_t strlen(const char* str);
int strcmp(const char* s1, const char* s2);
void strcpy(char* dest, const char* src);

// Inline I/O functions
static inline uint8_t inb(uint16_t port) {
    uint8_t result;
    __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

static inline void outb(uint16_t port, uint8_t data) {
    __asm__ volatile("outb %0, %1" : : "a"(data), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t result;
    __asm__ volatile("inw %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

static inline void outw(uint16_t port, uint16_t data) {
    __asm__ volatile("outw %0, %1" : : "a"(data), "Nd"(port));
}

#endif // BENOS_H
