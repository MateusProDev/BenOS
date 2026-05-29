/* BenOS - Graphics Library
 * Framebuffer operations, shape drawing, and text rendering
 * Pure C implementation for 32-bit color framebuffer
 */

#include "benos.h"

/* Global framebuffer information */
static framebuffer_t fb;

/* 8x8 bitmap font (ASCII 32-127) */
static const uint8_t font_8x8[95][8] = {
    /* Space (32) */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    /* ! (33) */
    {0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x18, 0x00},
    /* " (34) */
    {0x36, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    /* # (35) */
    {0x36, 0x36, 0x7F, 0x36, 0x7F, 0x36, 0x36, 0x00},
    /* $ (36) */
    {0x0C, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x0C, 0x00},
    /* % (37) */
    {0x00, 0x63, 0x33, 0x18, 0x0C, 0x66, 0x63, 0x00},
    /* & (38) */
    {0x1C, 0x36, 0x1C, 0x6E, 0x3B, 0x33, 0x6E, 0x00},
    /* ' (39) */
    {0x06, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00},
    /* ( (40) */
    {0x18, 0x0C, 0x06, 0x06, 0x06, 0x0C, 0x18, 0x00},
    /* ) (41) */
    {0x06, 0x0C, 0x18, 0x18, 0x18, 0x0C, 0x06, 0x00},
    /* * (42) */
    {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00},
    /* + (43) */
    {0x00, 0x0C, 0x0C, 0x3F, 0x0C, 0x0C, 0x00, 0x00},
    /* , (44) */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x06, 0x00},
    /* - (45) */
    {0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00},
    /* . (46) */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00},
    /* / (47) */
    {0x60, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01, 0x00},
    /* 0 (48) */
    {0x3E, 0x63, 0x73, 0x7B, 0x6F, 0x67, 0x3E, 0x00},
    /* 1 (49) */
    {0x0C, 0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x00},
    /* 2 (50) */
    {0x1E, 0x33, 0x30, 0x1C, 0x06, 0x33, 0x3F, 0x00},
    /* 3 (51) */
    {0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00},
    /* 4 (52) */
    {0x38, 0x3C, 0x36, 0x33, 0x7F, 0x30, 0x78, 0x00},
    /* 5 (53) */
    {0x3F, 0x03, 0x1F, 0x30, 0x30, 0x33, 0x1E, 0x00},
    /* 6 (54) */
    {0x1C, 0x06, 0x03, 0x1F, 0x33, 0x33, 0x1E, 0x00},
    /* 7 (55) */
    {0x3F, 0x33, 0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x00},
    /* 8 (56) */
    {0x1E, 0x33, 0x33, 0x1E, 0x33, 0x33, 0x1E, 0x00},
    /* 9 (57) */
    {0x1E, 0x33, 0x33, 0x3E, 0x30, 0x18, 0x0E, 0x00},
    /* : (58) */
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x00},
    /* ; (59) */
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x06, 0x00},
    /* < (60) */
    {0x18, 0x0C, 0x06, 0x03, 0x06, 0x0C, 0x18, 0x00},
    /* = (61) */
    {0x00, 0x00, 0x3F, 0x00, 0x00, 0x3F, 0x00, 0x00},
    /* > (62) */
    {0x06, 0x0C, 0x18, 0x30, 0x18, 0x0C, 0x06, 0x00},
    /* ? (63) */
    {0x1E, 0x33, 0x30, 0x18, 0x0C, 0x00, 0x0C, 0x00},
    /* @ (64) */
    {0x3E, 0x63, 0x7B, 0x7B, 0x7B, 0x03, 0x1E, 0x00},
    /* A (65) */
    {0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00},
    /* B (66) */
    {0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00},
    /* C (67) */
    {0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00},
    /* D (68) */
    {0x1F, 0x36, 0x66, 0x66, 0x66, 0x36, 0x1F, 0x00},
    /* E (69) */
    {0x7F, 0x46, 0x06, 0x0E, 0x06, 0x46, 0x7F, 0x00},
    /* F (70) */
    {0x7F, 0x46, 0x06, 0x0E, 0x06, 0x06, 0x0F, 0x00},
    /* G (71) */
    {0x3C, 0x66, 0x03, 0x03, 0x73, 0x66, 0x7C, 0x00},
    /* H (72) */
    {0x33, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33, 0x00},
    /* I (73) */
    {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},
    /* J (74) */
    {0x78, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E, 0x00},
    /* K (75) */
    {0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00},
    /* L (76) */
    {0x0F, 0x06, 0x06, 0x06, 0x46, 0x66, 0x7F, 0x00},
    /* M (77) */
    {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00},
    /* N (78) */
    {0x63, 0x67, 0x6F, 0x7B, 0x73, 0x63, 0x63, 0x00},
    /* O (79) */
    {0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00},
    /* P (80) */
    {0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00},
    /* Q (81) */
    {0x1E, 0x33, 0x33, 0x33, 0x3B, 0x1E, 0x38, 0x00},
    /* R (82) */
    {0x3F, 0x66, 0x66, 0x3E, 0x36, 0x66, 0x67, 0x00},
    /* S (83) */
    {0x1E, 0x33, 0x06, 0x1C, 0x30, 0x33, 0x1E, 0x00},
    /* T (84) */
    {0x7F, 0x2A, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},
    /* U (85) */
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3F, 0x00},
    /* V (86) */
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00},
    /* W (87) */
    {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00},
    /* X (88) */
    {0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00},
    /* Y (89) */
    {0x33, 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x00},
    /* Z (90) */
    {0x7F, 0x63, 0x31, 0x18, 0x4C, 0x66, 0x7F, 0x00},
    /* [ (91) */
    {0x1E, 0x06, 0x06, 0x06, 0x06, 0x06, 0x1E, 0x00},
    /* \ (92) */
    {0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x40, 0x00},
    /* ] (93) */
    {0x1E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x1E, 0x00},
    /* ^ (94) */
    {0x08, 0x1C, 0x36, 0x63, 0x00, 0x00, 0x00, 0x00},
    /* _ (95) */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF},
    /* ` (96) */
    {0x0C, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00},
    /* a (97) */
    {0x00, 0x00, 0x1E, 0x30, 0x3E, 0x33, 0x6E, 0x00},
    /* b (98) */
    {0x07, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3B, 0x00},
    /* c (99) */
    {0x00, 0x00, 0x1E, 0x33, 0x03, 0x33, 0x1E, 0x00},
    /* d (100) */
    {0x38, 0x30, 0x30, 0x3e, 0x33, 0x33, 0x6E, 0x00},
    /* e (101) */
    {0x00, 0x00, 0x1E, 0x33, 0x3f, 0x03, 0x1E, 0x00},
    /* f (102) */
    {0x1C, 0x36, 0x06, 0x0f, 0x06, 0x06, 0x0F, 0x00},
    /* g (103) */
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x1F},
    /* h (104) */
    {0x07, 0x06, 0x36, 0x6E, 0x66, 0x66, 0x67, 0x00},
    /* i (105) */
    {0x0C, 0x00, 0x0E, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},
    /* j (106) */
    {0x30, 0x00, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E},
    /* k (107) */
    {0x07, 0x06, 0x66, 0x36, 0x1E, 0x36, 0x67, 0x00},
    /* l (108) */
    {0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},
    /* m (109) */
    {0x00, 0x00, 0x33, 0x7F, 0x7F, 0x6B, 0x63, 0x00},
    /* n (110) */
    {0x00, 0x00, 0x1F, 0x33, 0x33, 0x33, 0x33, 0x00},
    /* o (111) */
    {0x00, 0x00, 0x1E, 0x33, 0x33, 0x33, 0x1E, 0x00},
    /* p (112) */
    {0x00, 0x00, 0x3B, 0x66, 0x66, 0x3E, 0x06, 0x0F},
    /* q (113) */
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x78},
    /* r (114) */
    {0x00, 0x00, 0x3B, 0x6E, 0x66, 0x06, 0x0F, 0x00},
    /* s (115) */
    {0x00, 0x00, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x00},
    /* t (116) */
    {0x08, 0x0C, 0x3E, 0x0C, 0x0C, 0x2C, 0x18, 0x00},
    /* u (117) */
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x33, 0x6E, 0x00},
    /* v (118) */
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00},
    /* w (119) */
    {0x00, 0x00, 0x63, 0x6B, 0x7F, 0x7F, 0x36, 0x00},
    /* x (120) */
    {0x00, 0x00, 0x63, 0x36, 0x1C, 0x36, 0x63, 0x00},
    /* y (121) */
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x3E, 0x30, 0x1F},
    /* z (122) */
    {0x00, 0x00, 0x3F, 0x19, 0x0C, 0x26, 0x3F, 0x00},
    /* { (123) */
    {0x38, 0x0C, 0x0C, 0x07, 0x0C, 0x0C, 0x38, 0x00},
    /* | (124) */
    {0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00},
    /* } (125) */
    {0x07, 0x0C, 0x0C, 0x38, 0x0C, 0x0C, 0x07, 0x00},
    /* ~ (126) */
    {0x6E, 0x3B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
};

/* Initialize graphics from Stivale2 framebuffer tag */
void init_graphics(struct stivale2_struct_tag_framebuffer* fb_tag) {
    if (!fb_tag) return;
    
    fb.address = (uint8_t*)(uint64_t)fb_tag->framebuffer_addr;
    fb.width = fb_tag->framebuffer_width;
    fb.height = fb_tag->framebuffer_height;
    fb.pitch = fb_tag->framebuffer_pitch;
    fb.bpp = fb_tag->framebuffer_bpp;
}

/* Convert RGB to 32-bit color (assuming RGBA format) */
static inline uint32_t rgb_to_color(uint8_t r, uint8_t g, uint8_t b) {
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | (255 << 24);
}

/* Put a pixel at the given coordinates */
void put_pixel(int x, int y, uint32_t color) {
    if (x < 0 || x >= (int)fb.width || y < 0 || y >= (int)fb.height) return;
    
    uint32_t* pixel = (uint32_t*)(fb.address + y * fb.pitch + x * (fb.bpp / 8));
    *pixel = color;
}

/* Get a pixel at the given coordinates */
uint32_t get_pixel(int x, int y) {
    if (x < 0 || x >= (int)fb.width || y < 0 || y >= (int)fb.height) return 0;
    
    uint32_t* pixel = (uint32_t*)(fb.address + y * fb.pitch + x * (fb.bpp / 8));
    return *pixel;
}

/* Draw a filled rectangle */
void draw_rect(int x, int y, int width, int height, uint32_t color) {
    for (int py = y; py < y + height; py++) {
        for (int px = x; px < x + width; px++) {
            put_pixel(px, py, color);
        }
    }
}

/* Draw a rounded rectangle (simplified) */
void draw_rounded_rect(int x, int y, int width, int height, int radius, uint32_t color) {
    /* Draw main rectangle */
    draw_rect(x + radius, y, width - 2 * radius, height, color);
    draw_rect(x, y + radius, width, height - 2 * radius, color);
    
    /* Draw rounded corners (simplified circles) */
    draw_circle(x + radius, y + radius, radius, color);
    draw_circle(x + width - radius - 1, y + radius, radius, color);
    draw_circle(x + radius, y + height - radius - 1, radius, color);
    draw_circle(x + width - radius - 1, y + height - radius - 1, radius, color);
}

/* Draw a circle using midpoint algorithm */
void draw_circle(int cx, int cy, int radius, uint32_t color) {
    int x = 0;
    int y = radius;
    int d = 1 - radius;
    
    while (x <= y) {
        /* Draw 8 octants */
        put_pixel(cx + x, cy + y, color);
        put_pixel(cx - x, cy + y, color);
        put_pixel(cx + x, cy - y, color);
        put_pixel(cx - x, cy - y, color);
        put_pixel(cx + y, cy + x, color);
        put_pixel(cx - y, cy + x, color);
        put_pixel(cx + y, cy - x, color);
        put_pixel(cx - y, cy - x, color);
        
        if (d < 0) {
            d += 2 * x + 3;
        } else {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/* Draw a single character using 8x8 bitmap font */
void draw_char(int x, int y, char c, uint32_t color) {
    if (c < 32 || c > 126) c = 32; /* Default to space for non-printable */
    
    int font_index = c - 32;
    const uint8_t* glyph = font_8x8[font_index];
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (glyph[row] & (1 << (7 - col))) {
                put_pixel(x + col, y + row, color);
            }
        }
    }
}

/* Draw a string */
void draw_string(int x, int y, const char* str, uint32_t color) {
    int current_x = x;
    int current_y = y;
    
    while (*str) {
        if (*str == '\n') {
            current_x = x;
            current_y += 10; /* Line height */
        } else {
            draw_char(current_x, current_y, *str, color);
            current_x += 8; /* Character width */
        }
        str++;
    }
}

/* Calculate string width */
int string_width(const char* str) {
    int width = 0;
    while (*str) {
        if (*str == '\n') {
            /* Reset for next line */
            width = 0;
        } else {
            width += 8;
        }
        str++;
    }
    return width;
}

/* Draw a button */
void draw_button(button_t* btn) {
    uint32_t color = btn->selected ? btn->color_hover : btn->color_normal;
    
    /* Draw button background with rounded corners */
    draw_rounded_rect(btn->x, btn->y, btn->width, btn->height, 10, color);
    
    /* Draw button text centered */
    int text_x = btn->x + (btn->width - string_width(btn->text)) / 2;
    int text_y = btn->y + (btn->height - 8) / 2;
    draw_string(text_x, text_y, btn->text, 0xFFFFFF);
}

/* Draw a text input field */
void draw_text_input(text_input_t* input) {
    /* Draw input background */
    uint32_t bg_color = input->active ? 0x404040 : 0x303030;
    draw_rect(input->x, input->y, input->width, input->height, bg_color);
    
    /* Draw border */
    uint32_t border_color = input->active ? 0x00FF00 : 0x606060;
    draw_rect(input->x, input->y, input->width, 2, border_color);
    draw_rect(input->x, input->y + input->height - 2, input->width, 2, border_color);
    draw_rect(input->x, input->y, 2, input->height, border_color);
    draw_rect(input->x + input->width - 2, input->y, 2, input->height, border_color);
    
    /* Draw text */
    draw_string(input->x + 5, input->y + (input->height - 8) / 2, input->buffer, 0xFFFFFF);
    
    /* Draw cursor if active */
    if (input->active) {
        int cursor_x = input->x + 5 + string_width(input->buffer);
        draw_rect(cursor_x, input->y + 5, 2, input->height - 10, 0xFFFFFF);
    }
}

/* Draw background gradient (navy to black) */
void draw_background_gradient(void) {
    for (int y = 0; y < (int)fb.height; y++) {
        /* Calculate gradient color */
        float ratio = (float)y / fb.height;
        uint8_t r = (uint8_t)(0 * (1.0f - ratio) + 0 * ratio);
        uint8_t g = (uint8_t)(30 * (1.0f - ratio) + 0 * ratio);
        uint8_t b = (uint8_t)(60 * (1.0f - ratio) + 0 * ratio);
        uint32_t color = rgb_to_color(r, g, b);
        
        /* Draw horizontal line */
        for (int x = 0; x < (int)fb.width; x++) {
            put_pixel(x, y, color);
        }
    }
}

/* Draw main window */
void draw_main_window(void) {
    /* Window dimensions */
    int window_x = (fb.width - 800) / 2;
    int window_y = (fb.height - 500) / 2;
    int window_width = 800;
    int window_height = 500;
    
    /* Draw window background */
    draw_rounded_rect(window_x, window_y, window_width, window_height, 20, 0x2A2A2A);
    
    /* Draw window border */
    draw_rounded_rect(window_x, window_y, window_width, window_height, 20, 0x404040);
    draw_rounded_rect(window_x + 2, window_y + 2, window_width - 4, window_height - 4, 18, 0x2A2A2A);
    
    /* Draw title bar */
    draw_rect(window_x + 20, window_y + 20, window_width - 40, 40, 0x1A1A1A);
    
    /* Draw title */
    int title_x = window_x + (window_width - string_width("BenOS - Rastro Zero")) / 2;
    draw_string(title_x, window_y + 35, "BenOS - Rastro Zero", 0xFFFFFF);
    
    /* Draw window content area */
    draw_rect(window_x + 20, window_y + 70, window_width - 40, window_height - 90, 0x1A1A1A);
}

/* Draw random pattern background */
void draw_random_background(void) {
    uint32_t seed = rdtsc();
    
    for (int y = 0; y < (int)fb.height; y++) {
        for (int x = 0; x < (int)fb.width; x++) {
            uint32_t r = ((x + seed) % 40) + 10;
            uint32_t g = ((y + seed) % 40) + 10;
            uint32_t b = ((x + y + seed) % 80) + 20;
            uint32_t color = rgb_to_color(r, g, b);
            put_pixel(x, y, color);
        }
    }
}

/* Draw section-specific background */
void draw_section_background(int section) {
    switch (section) {
        case 0: /* Main menu - dark blue gradient */
            for (int y = 0; y < (int)fb.height; y++) {
                float ratio = (float)y / fb.height;
                uint8_t r = (uint8_t)(10 * (1.0f - ratio));
                uint8_t g = (uint8_t)(20 * (1.0f - ratio) + 10 * ratio);
                uint8_t b = (uint8_t)(50 * (1.0f - ratio) + 20 * ratio);
                uint32_t color = rgb_to_color(r, g, b);
                for (int x = 0; x < (int)fb.width; x++) {
                    put_pixel(x, y, color);
                }
            }
            break;
        case 1: /* Terminal - black */
            for (int y = 0; y < (int)fb.height; y++) {
                for (int x = 0; x < (int)fb.width; x++) {
                    put_pixel(x, y, 0x000000);
                }
            }
            break;
        case 2: /* Network - dark cyan */
            for (int y = 0; y < (int)fb.height; y++) {
                float ratio = (float)y / fb.height;
                uint8_t r = (uint8_t)(10 * (1.0f - ratio));
                uint8_t g = (uint8_t)(40 * (1.0f - ratio) + 20 * ratio);
                uint8_t b = (uint8_t)(50 * (1.0f - ratio) + 30 * ratio);
                uint32_t color = rgb_to_color(r, g, b);
                for (int x = 0; x < (int)fb.width; x++) {
                    put_pixel(x, y, color);
                }
            }
            break;
        case 3: /* Browser - dark gray */
            for (int y = 0; y < (int)fb.height; y++) {
                float ratio = (float)y / fb.height;
                uint8_t r = (uint8_t)(20 * (1.0f - ratio) + 10 * ratio);
                uint8_t g = (uint8_t)(20 * (1.0f - ratio) + 10 * ratio);
                uint8_t b = (uint8_t)(20 * (1.0f - ratio) + 10 * ratio);
                uint32_t color = rgb_to_color(r, g, b);
                for (int x = 0; x < (int)fb.width; x++) {
                    put_pixel(x, y, color);
                }
            }
            break;
        case 4: /* Netconfig - dark purple */
            for (int y = 0; y < (int)fb.height; y++) {
                float ratio = (float)y / fb.height;
                uint8_t r = (uint8_t)(30 * (1.0f - ratio) + 10 * ratio);
                uint8_t g = (uint8_t)(10 * (1.0f - ratio));
                uint8_t b = (uint8_t)(40 * (1.0f - ratio) + 20 * ratio);
                uint32_t color = rgb_to_color(r, g, b);
                for (int x = 0; x < (int)fb.width; x++) {
                    put_pixel(x, y, color);
                }
            }
            break;
        case 5: /* Browser - dark teal */
            for (int y = 0; y < (int)fb.height; y++) {
                float ratio = (float)y / fb.height;
                uint8_t r = (uint8_t)(10 * (1.0f - ratio));
                uint8_t g = (uint8_t)(40 * (1.0f - ratio) + 20 * ratio);
                uint8_t b = (uint8_t)(50 * (1.0f - ratio) + 30 * ratio);
                uint32_t color = rgb_to_color(r, g, b);
                for (int x = 0; x < (int)fb.width; x++) {
                    put_pixel(x, y, color);
                }
            }
            break;
        default:
            draw_background_gradient();
            break;
    }
}

/* Draw status bar at bottom */
void draw_status_bar(void) {
    /* Draw status bar background */
    draw_rect(0, fb.height - 30, fb.width, 30, 0x222222);
    
    /* Draw status bar border */
    draw_rect(0, fb.height - 30, fb.width, 1, 0x444444);
    
    /* Draw status text */
    draw_string(10, fb.height - 22, "BenOS v1.0", 0x00FF00);
    
    /* Draw separator */
    draw_string(120, fb.height - 22, "|", 0x666666);
    
    /* Draw network status */
    draw_string(140, fb.height - 22, "Network: ", 0xAAAAAA);
    draw_string(210, fb.height - 22, "Connected", 0x00FF00);
    
    /* Draw separator */
    draw_string(290, fb.height - 22, "|", 0x666666);
    
    /* Draw anonymity status */
    draw_string(310, fb.height - 22, "Anonymity: ", 0xAAAAAA);
    extern int anonymity_enabled;
    draw_string(390, fb.height - 22, anonymity_enabled ? "Active" : "Inactive", 
               anonymity_enabled ? 0x00FF00 : 0xFF0000);
    
    /* Draw time placeholder */
    draw_string(fb.width - 80, fb.height - 22, "00:00:00", 0xFFFFFF);
}
