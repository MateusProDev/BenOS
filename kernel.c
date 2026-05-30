// BenOS Kernel Main - Minimal Desktop (Direct Framebuffer)
#include "benos.h"

// VGA text mode constants (for debugging)
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY 0xB8000

// Global variables for graphics
uint32_t* framebuffer = (uint32_t*)FRAMEBUFFER_ADDRESS;
uint32_t framebuffer_pitch = SCREEN_PITCH;
uint32_t framebuffer_width = SCREEN_WIDTH;
uint32_t framebuffer_height = SCREEN_HEIGHT;
uint32_t framebuffer_bpp = SCREEN_BPP;

// Keyboard state
uint8_t keyboard_state[128] = {0};

// Mouse state
point_t mouse_pos = {SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2};
uint8_t mouse_buttons = 0;

// Desktop colors (RGBA format for BGA)
uint32_t wallpaper_pixel = 0xFF7E231A;    // Deep blue (RGBA, little-endian)
uint32_t taskbar_pixel = 0xFF212121;      // Dark gray taskbar
uint32_t icon1_pixel = 0xFF07C1FF;        // Yellow (Files)
uint32_t icon2_pixel = 0xFF504CAF;        // Green (Terminal)
uint32_t icon3_pixel = 0xFFF32119;        // Blue (Settings)
uint32_t icon4_pixel = 0xFF36F4F4;        // Red (Help)
uint32_t icon5_pixel = 0xFFB0279C;        // Purple (About)
uint32_t text_pixel = 0xFFFFFFFF;         // White text

// Put pixel directly to framebuffer (RGB 24-bit format)
static inline void put_pixel_fb(int32_t x, int32_t y, uint32_t pixel) {
    if (x < 0 || x >= (int32_t)framebuffer_width || y < 0 || y >= (int32_t)framebuffer_height) {
        return;
    }
    
    uint32_t offset = y * framebuffer_pitch + x * (framebuffer_bpp / 8);
    
    // Write as RGB (24-bit) instead of RGBA (32-bit)
    uint8_t* byte_ptr = (uint8_t*)((uint32_t)framebuffer + offset);
    byte_ptr[0] = pixel & 0xFF;         // Blue
    byte_ptr[1] = (pixel >> 8) & 0xFF;  // Green
    byte_ptr[2] = (pixel >> 16) & 0xFF; // Red
}

// Draw rectangle directly to framebuffer
static void draw_rect_fb(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t pixel) {
    int32_t py;
    for (py = y; py < y + height && py < (int32_t)framebuffer_height; py++) {
        int32_t px;
        for (px = x; px < x + width && px < (int32_t)framebuffer_width; px++) {
            put_pixel_fb(px, py, pixel);
        }
    }
}

// Simple text drawing (8x8 font approximation)
static void draw_char_fb(int32_t x, int32_t y, char c, uint32_t pixel) {
    // Simple 5x7 font for basic characters
    static const uint8_t font[128][7] = {
        ['A'] = {0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66},
        ['B'] = {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C},
        ['C'] = {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C},
        ['D'] = {0x78, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0x78},
        ['E'] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E},
        ['F'] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x60},
        ['G'] = {0x3C, 0x66, 0x60, 0x6E, 0x66, 0x66, 0x3C},
        ['H'] = {0x66, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66},
        ['I'] = {0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C},
        ['L'] = {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E},
        ['M'] = {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63},
        ['N'] = {0x66, 0x76, 0x7E, 0x7E, 0x6E, 0x66, 0x66},
        ['O'] = {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C},
        ['P'] = {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60},
        ['R'] = {0x7C, 0x66, 0x66, 0x7C, 0x6C, 0x66, 0x66},
        ['S'] = {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C},
        ['T'] = {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18},
        ['U'] = {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C},
        ['V'] = {0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18},
        ['Y'] = {0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x18},
        [' '] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    };
    
    int32_t row;
    for (row = 0; row < 7; row++) {
        uint8_t font_row = font[(uint8_t)c][row];
        int32_t col;
        for (col = 0; col < 5; col++) {
            if (font_row & (0x10 >> col)) {
                put_pixel_fb(x + col, y + row, pixel);
            }
        }
    }
}

// Draw text string
static void draw_text_fb(int32_t x, int32_t y, const char* str, uint32_t pixel) {
    int32_t offset = 0;
    while (str[offset] != '\0') {
        draw_char_fb(x + offset * 6, y, str[offset], pixel);
        offset++;
    }
}

// Draw wallpaper (solid blue background)
static void draw_wallpaper_fb(void) {
    draw_rect_fb(0, 0, (int32_t)framebuffer_width, (int32_t)framebuffer_height, wallpaper_pixel);
}

// Draw taskbar
static void draw_taskbar_fb(void) {
    int32_t taskbar_height = 40;
    int32_t taskbar_y = (int32_t)framebuffer_height - taskbar_height;
    draw_rect_fb(0, taskbar_y, (int32_t)framebuffer_width, taskbar_height, taskbar_pixel);
    
    // Start button
    draw_rect_fb(10, taskbar_y + 5, 80, 30, 0xFF0078D7);
    
    // Clock area
    draw_rect_fb((int32_t)framebuffer_width - 80, taskbar_y + 5, 70, 30, 0xFF3C3C3C);
}

// Draw desktop icons with labels
static void draw_desktop_icons_fb(void) {
    // Icon 1 - Files (Filesystem)
    draw_rect_fb(50, 50, 64, 64, icon1_pixel);
    draw_text_fb(50, 120, "FILES", text_pixel);
    
    // Icon 2 - Terminal (Shell)
    draw_rect_fb(50, 150, 64, 64, icon2_pixel);
    draw_text_fb(50, 220, "TERMINAL", text_pixel);
    
    // Icon 3 - Settings (Configuration)
    draw_rect_fb(50, 250, 64, 64, icon3_pixel);
    draw_text_fb(50, 320, "SETTINGS", text_pixel);
    
    // Icon 4 - Help (Documentation)
    draw_rect_fb(50, 350, 64, 64, icon4_pixel);
    draw_text_fb(50, 420, "HELP", text_pixel);
    
    // Icon 5 - About (System Info)
    draw_rect_fb(50, 450, 64, 64, icon5_pixel);
    draw_text_fb(50, 520, "ABOUT", text_pixel);
}

// Initialize BGA directly
static void init_bga_direct(void) {
    // Disable BGA
    outw(BGA_INDEX_PORT, BGA_ENABLE);
    outw(BGA_DATA_PORT, 0);
    
    // Set resolution to 1024x768x32
    outw(BGA_INDEX_PORT, BGA_XRES);
    outw(BGA_DATA_PORT, 1024);
    
    outw(BGA_INDEX_PORT, BGA_YRES);
    outw(BGA_DATA_PORT, 768);
    
    outw(BGA_INDEX_PORT, BGA_BPP);
    outw(BGA_DATA_PORT, 32);
    
    // Enable BGA
    outw(BGA_INDEX_PORT, BGA_ENABLE);
    outw(BGA_DATA_PORT, 0x40);
    
    // Enable LFB
    outw(BGA_INDEX_PORT, BGA_VBE_IF);
    outw(BGA_DATA_PORT, 0x01);
}

// Main kernel function
void kernel_main(void) {
    // Initialize BGA directly
    init_bga_direct();
    
    // Draw wallpaper directly to framebuffer
    draw_wallpaper_fb();
    
    // Draw taskbar directly to framebuffer
    draw_taskbar_fb();
    
    // Draw desktop icons directly to framebuffer
    draw_desktop_icons_fb();
    
    // Halt - no loop, just display the desktop
    while (1) {
        __asm__ volatile("hlt");
    }
}
