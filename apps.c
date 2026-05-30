// BenOS Applications
// File explorer, text editor, paint with optimized UI
#include "benos.h"

// Current app state
static uint32_t current_app = APP_TYPE_NONE;

// File explorer state
static gfs_file_entry_t file_entries[GFS_MAX_FILES];
static uint32_t file_count = 0;
static uint32_t selected_file = 0;

// Text editor state
static char text_buffer[4096];
static uint32_t text_length = 0;
static uint32_t cursor_pos = 0;

// Paint state
static uint8_t paint_canvas[64 * 64];
static color_t paint_color = {255, 255, 255, 255};
static uint32_t paint_brush_size = 1;

// Initialize apps
void init_apps(void) {
    current_app = APP_TYPE_NONE;
    
    // Clear paint canvas
    memset(paint_canvas, 0, sizeof(paint_canvas));
    
    // Clear text buffer
    memset(text_buffer, 0, sizeof(text_buffer));
    text_length = 0;
    cursor_pos = 0;
}

// Draw window with rounded corners and border
static void draw_window(window_t* window) {
    // Draw window background
    draw_rect(window->rect, window->bg_color);
    
    // Draw window border
    rect_t border = window->rect;
    border.width = 2;
    draw_rect(border, window->border_color);
    
    border.x = window->rect.x + window->rect.width - 2;
    draw_rect(border, window->border_color);
    
    border = window->rect;
    border.height = 2;
    draw_rect(border, window->border_color);
    
    border.y = window->rect.y + window->rect.height - 2;
    draw_rect(border, window->border_color);
    
    // Draw rounded corners
    color_t corner_color = window->border_color;
    draw_circle(window->rect.x + 2, window->rect.y + 2, 2, corner_color);
    draw_circle(window->rect.x + window->rect.width - 3, window->rect.y + 2, 2, corner_color);
    draw_circle(window->rect.x + 2, window->rect.y + window->rect.height - 3, 2, corner_color);
    draw_circle(window->rect.x + window->rect.width - 3, window->rect.y + window->rect.height - 3, 2, corner_color);
}

// Run file explorer
void run_file_explorer(void) {
    current_app = APP_TYPE_FILE_EXPLORER;
    
    // Window setup
    window_t window;
    window.rect.x = 100;
    window.rect.y = 100;
    window.rect.width = 600;
    window.rect.height = 400;
    window.bg_color.b = 50;
    window.bg_color.g = 50;
    window.bg_color.r = 50;
    window.bg_color.a = 255;
    window.border_color.b = 100;
    window.border_color.g = 100;
    window.border_color.r = 100;
    window.border_color.a = 255;
    window.is_visible = 1;
    window.is_active = 1;
    
    // List files
    file_count = gfs_list_files(file_entries, GFS_MAX_FILES);
    
    // Draw window
    draw_window(&window);
    
    // Draw title
    color_t title_color;
    title_color.b = 255;
    title_color.g = 255;
    title_color.r = 255;
    title_color.a = 255;
    draw_text(window.rect.x + 10, window.rect.y + 10, "File Explorer", title_color);
    
    // Draw files
    color_t text_color;
    text_color.b = 200;
    text_color.g = 200;
    text_color.r = 200;
    text_color.a = 255;
    color_t selected_color;
    selected_color.b = 255;
    selected_color.g = 150;
    selected_color.r = 100;
    selected_color.a = 255;
    
    uint32_t i = 0;
    while (i < file_count && i < 20) {
        color_t color = (i == selected_file) ? selected_color : text_color;
        draw_text(window.rect.x + 10, window.rect.y + 40 + i * 20, file_entries[i].name, color);
        i++;
    }
}

// Run text editor
void run_text_editor(void) {
    current_app = APP_TYPE_TEXT_EDITOR;
    
    // Window setup
    window_t window;
    window.rect.x = 150;
    window.rect.y = 150;
    window.rect.width = 500;
    window.rect.height = 350;
    window.bg_color.b = 30;
    window.bg_color.g = 30;
    window.bg_color.r = 30;
    window.bg_color.a = 255;
    window.border_color.b = 80;
    window.border_color.g = 80;
    window.border_color.r = 80;
    window.border_color.a = 255;
    window.is_visible = 1;
    window.is_active = 1;
    
    // Draw window
    draw_window(&window);
    
    // Draw title
    color_t title_color;
    title_color.b = 255;
    title_color.g = 255;
    title_color.r = 255;
    title_color.a = 255;
    draw_text(window.rect.x + 10, window.rect.y + 10, "Text Editor", title_color);
    
    // Draw text buffer
    color_t text_color;
    text_color.b = 200;
    text_color.g = 200;
    text_color.r = 200;
    text_color.a = 255;
    draw_text(window.rect.x + 10, window.rect.y + 40, text_buffer, text_color);
    
    // Draw cursor
    color_t cursor_color;
    cursor_color.b = 255;
    cursor_color.g = 255;
    cursor_color.r = 0;
    cursor_color.a = 255;
    rect_t cursor_rect;
    cursor_rect.x = window.rect.x + 10 + cursor_pos * 8;
    cursor_rect.y = window.rect.y + 40;
    cursor_rect.width = 8;
    cursor_rect.height = 16;
    draw_rect(cursor_rect, cursor_color);
}

// Run paint
void run_paint(void) {
    current_app = APP_TYPE_PAINT;
    
    // Window setup
    window_t window;
    window.rect.x = 200;
    window.rect.y = 200;
    window.rect.width = 400;
    window.rect.height = 400;
    window.bg_color.b = 40;
    window.bg_color.g = 40;
    window.bg_color.r = 40;
    window.bg_color.a = 255;
    window.border_color.b = 100;
    window.border_color.g = 100;
    window.border_color.r = 100;
    window.border_color.a = 255;
    window.is_visible = 1;
    window.is_active = 1;
    
    // Draw window
    draw_window(&window);
    
    // Draw title
    color_t title_color;
    title_color.b = 255;
    title_color.g = 255;
    title_color.r = 255;
    title_color.a = 255;
    draw_text(window.rect.x + 10, window.rect.y + 10, "Paint (64x64)", title_color);
    
    // Draw paint canvas
    rect_t canvas_rect;
    canvas_rect.x = window.rect.x + 50;
    canvas_rect.y = window.rect.y + 50;
    canvas_rect.width = 256;
    canvas_rect.height = 256;
    
    color_t canvas_bg;
    canvas_bg.b = 0;
    canvas_bg.g = 0;
    canvas_bg.r = 0;
    canvas_bg.a = 255;
    draw_rect(canvas_rect, canvas_bg);
    
    // Draw pixels (scaled 4x)
    uint32_t y = 64;
    while (y--) {
        uint32_t x = 64;
        while (x--) {
            if (paint_canvas[y * 64 + x]) {
                color_t pixel_color;
                pixel_color.b = 255;
                pixel_color.g = 255;
                pixel_color.r = 255;
                pixel_color.a = 255;
                rect_t pixel_rect;
                pixel_rect.x = canvas_rect.x + x * 4;
                pixel_rect.y = canvas_rect.y + y * 4;
                pixel_rect.width = 4;
                pixel_rect.height = 4;
                draw_rect(pixel_rect, pixel_color);
            }
        }
    }
}
