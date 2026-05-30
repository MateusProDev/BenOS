// BenOS Graphics Driver
// Optimized BGA driver with double buffering
// Uses rep movsd for fast framebuffer copy
#include "benos.h"

// Pre-calculated screen offsets for cache efficiency
static uint32_t screen_offsets[SCREEN_HEIGHT];

// Initialize graphics subsystem
void init_graphics(void) {
    // Pre-calculate screen offsets for cache efficiency
    uint32_t y = SCREEN_HEIGHT;
    while (y--) {
        screen_offsets[y] = y * SCREEN_PITCH;
    }
    
    // Clear double buffer
    memset(double_buffer, 0, DOUBLE_BUFFER_SIZE);
}

// Set BGA resolution
void set_resolution(uint16_t width, uint16_t height, uint16_t bpp) {
    // Disable BGA
    outw(BGA_INDEX_PORT, BGA_ENABLE);
    outw(BGA_DATA_PORT, 0);
    
    // Set X resolution
    outw(BGA_INDEX_PORT, BGA_XRES);
    outw(BGA_DATA_PORT, width);
    
    // Set Y resolution
    outw(BGA_INDEX_PORT, BGA_YRES);
    outw(BGA_DATA_PORT, height);
    
    // Set BPP
    outw(BGA_INDEX_PORT, BGA_BPP);
    outw(BGA_DATA_PORT, bpp);
    
    // Enable BGA
    outw(BGA_INDEX_PORT, BGA_ENABLE);
    outw(BGA_DATA_PORT, 0x40);
    
    // Update global variables
    framebuffer_width = width;
    framebuffer_height = height;
    framebuffer_bpp = bpp;
    framebuffer_pitch = width * (bpp / 8);
}

// Flip double buffer to framebuffer using rep movsd (optimized)
void flip_buffer(void) {
    // Disable interrupts during copy
    __asm__ volatile("cli");
    
    // Use rep movsd for fast copy (4 bytes at a time)
    uint32_t* src = (uint32_t*)double_buffer;
    uint32_t* dest = framebuffer;
    uint32_t count = SCREEN_SIZE / 4;
    
    __asm__ volatile(
        "rep movsd"
        : "=S"(src), "=D"(dest), "=c"(count)
        : "S"(src), "D"(dest), "c"(count)
        : "memory"
    );
    
    // Re-enable interrupts
    __asm__ volatile("sti");
}

// Inline put_pixel function (optimized for performance)
static inline void put_pixel(int32_t x, int32_t y, color_t color) {
    // Bounds check
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
        return;
    }
    
    // Pre-calculated offset for cache efficiency
    uint32_t offset = screen_offsets[y] + x * 4;
    
    // Write pixel to double buffer
    uint32_t* pixel = (uint32_t*)(double_buffer + offset);
    *pixel = (color.a << 24) | (color.r << 16) | (color.g << 8) | color.b;
}

// Inline get_pixel function (optimized for performance)
static inline color_t get_pixel(int32_t x, int32_t y) {
    // Bounds check
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
        color_t black = {0, 0, 0, 255};
        return black;
    }
    
    // Pre-calculated offset for cache efficiency
    uint32_t offset = screen_offsets[y] + x * 4;
    
    // Read pixel from double buffer
    uint32_t pixel = *(uint32_t*)(double_buffer + offset);
    
    color_t color;
    color.b = pixel & 0xFF;
    color.g = (pixel >> 8) & 0xFF;
    color.r = (pixel >> 16) & 0xFF;
    color.a = (pixel >> 24) & 0xFF;
    
    return color;
}

// Draw filled rectangle (optimized with while loop)
void draw_rect(rect_t rect, color_t color) {
    // Clamp rectangle to screen bounds
    if (rect.x < 0) rect.x = 0;
    if (rect.y < 0) rect.y = 0;
    if (rect.x + rect.width > SCREEN_WIDTH) rect.width = SCREEN_WIDTH - rect.x;
    if (rect.y + rect.height > SCREEN_HEIGHT) rect.height = SCREEN_HEIGHT - rect.y;
    
    // Draw rectangle using while loop for performance
    int32_t y = rect.height;
    while (y--) {
        int32_t x = rect.width;
        while (x--) {
            put_pixel(rect.x + x, rect.y + y, color);
        }
    }
}

// Draw rounded rectangle with border
void draw_rounded_rect(rect_t rect, color_t color, uint32_t radius) {
    // Draw main rectangle
    draw_rect(rect, color);
    
    // Draw rounded corners (simplified)
    draw_circle(rect.x + radius, rect.y + radius, radius, color);
    draw_circle(rect.x + rect.width - radius, rect.y + radius, radius, color);
    draw_circle(rect.x + radius, rect.y + rect.height - radius, radius, color);
    draw_circle(rect.x + rect.width - radius, rect.y + rect.height - radius, radius, color);
}

// Draw filled circle (optimized with while loop)
void draw_circle(int32_t cx, int32_t cy, uint32_t radius, color_t color) {
    int32_t x = radius;
    int32_t y = 0;
    int32_t err = 0;
    
    while (x >= y) {
        // Draw 8-way symmetry
        put_pixel(cx + x, cy + y, color);
        put_pixel(cx + y, cy + x, color);
        put_pixel(cx - y, cy + x, color);
        put_pixel(cx - x, cy + y, color);
        put_pixel(cx - x, cy - y, color);
        put_pixel(cx - y, cy - x, color);
        put_pixel(cx + y, cy - x, color);
        put_pixel(cx + x, cy - y, color);
        
        if (err <= 0) {
            y += 1;
            err += 2 * y + 1;
        } else {
            x -= 1;
            err -= 2 * x + 1;
        }
    }
}

// Draw line using Bresenham's algorithm (optimized)
void draw_line(point_t start, point_t end, color_t color) {
    int32_t dx = end.x - start.x;
    int32_t dy = end.y - start.y;
    
    int32_t sx = (dx < 0) ? -1 : 1;
    int32_t sy = (dy < 0) ? -1 : 1;
    
    dx = (dx < 0) ? -dx : dx;
    dy = (dy < 0) ? -dy : dy;
    
    int32_t err = dx - dy;
    
    int32_t x = start.x;
    int32_t y = start.y;
    
    while (1) {
        put_pixel(x, y, color);
        
        if (x == end.x && y == end.y) {
            break;
        }
        
        int32_t e2 = 2 * err;
        
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

// Simple font data (8x8 bitmap)
static const uint8_t font_data[256][8] = {
    // Space (0x20)
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    // 'A' (0x41)
    {0x00, 0x00, 0x18, 0x3C, 0x66, 0x66, 0x7E, 0x66},
    // 'B' (0x42)
    {0x00, 0x00, 0x7C, 0x66, 0x7C, 0x66, 0x66, 0x7C},
    // 'C' (0x43)
    {0x00, 0x00, 0x3C, 0x66, 0x60, 0x60, 0x66, 0x3C},
    // 'D' (0x44)
    {0x00, 0x00, 0x78, 0x6C, 0x66, 0x66, 0x6C, 0x78},
    // 'E' (0x45)
    {0x00, 0x00, 0x7E, 0x60, 0x7C, 0x60, 0x60, 0x7E},
    // 'F' (0x46)
    {0x00, 0x00, 0x7E, 0x60, 0x7C, 0x60, 0x60, 0x60},
    // 'G' (0x47)
    {0x00, 0x00, 0x3C, 0x66, 0x60, 0x6E, 0x66, 0x3C},
    // 'H' (0x48)
    {0x00, 0x00, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66},
    // 'I' (0x49)
    {0x00, 0x00, 0x3C, 0x18, 0x18, 0x18, 0x18, 0x3C},
    // 'J' (0x4A)
    {0x00, 0x00, 0x1E, 0x0C, 0x0C, 0x0C, 0xCC, 0x78},
    // 'K' (0x4B)
    {0x00, 0x00, 0x66, 0x6C, 0x78, 0x6C, 0x66, 0x66},
    // 'L' (0x4C)
    {0x00, 0x00, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E},
    // 'M' (0x4D)
    {0x00, 0x00, 0x63, 0x77, 0x7F, 0x7B, 0x63, 0x63},
    // 'N' (0x4E)
    {0x00, 0x00, 0x66, 0x76, 0x7E, 0x7E, 0x76, 0x66},
    // 'O' (0x4F)
    {0x00, 0x00, 0x3C, 0x66, 0x66, 0x66, 0x66, 0x3C},
    // 'P' (0x50)
    {0x00, 0x00, 0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60},
    // 'Q' (0x51)
    {0x00, 0x00, 0x3C, 0x66, 0x66, 0x66, 0x3C, 0x0E},
    // 'R' (0x52)
    {0x00, 0x00, 0x7C, 0x66, 0x66, 0x7C, 0x6C, 0x66},
    // 'S' (0x53)
    {0x00, 0x00, 0x3C, 0x66, 0x60, 0x3C, 0x06, 0x7C},
    // 'T' (0x54)
    {0x00, 0x00, 0x7E, 0x18, 0x18, 0x18, 0x18, 0x18},
    // 'U' (0x55)
    {0x00, 0x00, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C},
    // 'V' (0x56)
    {0x00, 0x00, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18},
    // 'W' (0x57)
    {0x00, 0x00, 0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77},
    // 'X' (0x58)
    {0x00, 0x00, 0x66, 0x66, 0x3C, 0x18, 0x3C, 0x66},
    // 'Y' (0x59)
    {0x00, 0x00, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x18},
    // 'Z' (0x5A)
    {0x00, 0x00, 0x7E, 0x06, 0x0C, 0x18, 0x30, 0x7E},
    // '0' (0x30)
    {0x00, 0x00, 0x3C, 0x66, 0x6E, 0x76, 0x66, 0x3C},
    // '1' (0x31)
    {0x00, 0x00, 0x18, 0x38, 0x18, 0x18, 0x18, 0x7E},
    // '2' (0x32)
    {0x00, 0x00, 0x3C, 0x66, 0x06, 0x1C, 0x30, 0x7E},
    // '3' (0x33)
    {0x00, 0x00, 0x3C, 0x66, 0x06, 0x1C, 0x06, 0x7C},
    // '4' (0x34)
    {0x00, 0x00, 0x06, 0x0E, 0x1E, 0x66, 0x7E, 0x06},
    // '5' (0x35)
    {0x00, 0x00, 0x7E, 0x60, 0x7C, 0x06, 0x66, 0x3C},
    // '6' (0x36)
    {0x00, 0x00, 0x1C, 0x30, 0x60, 0x7C, 0x66, 0x3C},
    // '7' (0x37)
    {0x00, 0x00, 0x7E, 0x06, 0x0C, 0x18, 0x30, 0x30},
    // '8' (0x38)
    {0x00, 0x00, 0x3C, 0x66, 0x3C, 0x66, 0x66, 0x3C},
    // '9' (0x39)
    {0x00, 0x00, 0x3C, 0x66, 0x66, 0x3E, 0x06, 0x3C},
    // ':' (0x3A)
    {0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x18, 0x00},
    // '/' (0x2F)
    {0x00, 0x00, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x40},
    // '.' (0x2E)
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18},
};

// Draw text (optimized with while loop)
void draw_text(int32_t x, int32_t y, const char* text, color_t color) {
    int32_t pos = 0;
    while (text[pos] != '\0') {
        char c = text[pos];
        
        // Draw character
        uint8_t* char_data = (uint8_t*)font_data[(uint8_t)c];
        
        int32_t row = 8;
        while (row--) {
            uint8_t byte = char_data[row];
            
            int32_t col = 8;
            while (col--) {
                if (byte & (1 << (7 - col))) {
                    put_pixel(x + pos * 8 + col, y + row, color);
                }
            }
        }
        
        pos++;
    }
}

// Clear screen (optimized with memset)
void clear_screen(color_t color) {
    uint32_t pixel_color = (color.a << 24) | (color.r << 16) | (color.g << 8) | color.b;
    
    uint32_t* buffer = (uint32_t*)double_buffer;
    uint32_t count = DOUBLE_BUFFER_SIZE / 4;
    
    while (count--) {
        *buffer++ = pixel_color;
    }
}
