// BenOS Kernel Main - Adding filesystem driver
#include "benos.h"

// VGA text mode constants
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY 0xB8000

// VGA text mode color constants
#define VGA_COLOR_BLACK 0
#define VGA_COLOR_WHITE 15

// Global variables for graphics
uint32_t* framebuffer = (uint32_t*)FRAMEBUFFER_ADDRESS;
uint32_t framebuffer_pitch = SCREEN_PITCH;
uint32_t framebuffer_width = SCREEN_WIDTH;
uint32_t framebuffer_height = SCREEN_HEIGHT;
uint32_t framebuffer_bpp = SCREEN_BPP;

// Double buffer (16-byte aligned for SIMD)
uint8_t double_buffer[DOUBLE_BUFFER_SIZE] __attribute__((aligned(16)));

// Keyboard state
uint8_t keyboard_state[128] = {0};

// Mouse state
point_t mouse_pos = {SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2};
uint8_t mouse_buttons = 0;

// Write string to VGA text mode
static void vga_write_string(const char* str) {
    volatile uint16_t* vga = (volatile uint16_t*)VGA_MEMORY;
    
    uint32_t i = 0;
    while (str[i] != '\0') {
        vga[i] = (uint16_t)str[i] | (uint16_t)(VGA_COLOR_WHITE << 8);
        i++;
    }
}

// Clear VGA screen
static void vga_clear_screen(void) {
    volatile uint16_t* vga = (volatile uint16_t*)VGA_MEMORY;
    
    uint32_t i = 0;
    while (i < VGA_WIDTH * VGA_HEIGHT) {
        vga[i] = (uint16_t)' ' | (uint16_t)(VGA_COLOR_BLACK << 8);
        i++;
    }
}

// Main kernel function
void kernel_main(void) {
    // Clear screen
    vga_clear_screen();
    
    // Print message
    vga_write_string("BenOS - Initializing Graphics...");
    
    // Initialize graphics
    init_graphics();
    
    // Print success message
    vga_write_string("BenOS - Graphics Initialized!");
    
    // Initialize keyboard
    init_keyboard();
    
    // Print success message
    vga_write_string("BenOS - Keyboard Initialized!");
    
    // Initialize mouse
    init_mouse();
    
    // Print success message
    vga_write_string("BenOS - Mouse Initialized!");
    
    // Initialize filesystem
    init_gfs();
    
    // Print success message
    vga_write_string("BenOS - Filesystem Initialized!");
    
    // Clear screen with blue background
    color_t bg_color = {128, 0, 0, 255};
    clear_screen(bg_color);
    
    // Halt
    while (1) {
        // Update keyboard state
        keyboard_update_state();
        
        // Update mouse
        mouse_update();
        
        __asm__ volatile("hlt");
    }
}
