/* BenOS - PS/2 Mouse Driver
 * Handles mouse input via port 0x60
 * Supports basic mouse movement and button clicks
 */

#include "benos.h"

/* Mouse state */
static mouse_state_t mouse;
static int mouse_prev_left = 0;

/* Initialize mouse driver */
void init_mouse(void) {
    mouse.x = 400; /* Default center position */
    mouse.y = 300;
    mouse.left_button = 0;
    mouse.right_button = 0;
    mouse.middle_button = 0;
    mouse_prev_left = 0;
    
    /* Send mouse enable command (0xF4) to auxiliary device */
    outb(0x64, 0xD4); /* Write to auxiliary device */
    outb(0x60, 0xF4);  /* Enable mouse */
    
    /* Wait for acknowledgment */
    while (inb(0x60) != 0xFA);
}

/* Handle mouse interrupt (placeholder for future interrupt support) */
void mouse_handle_interrupt(void) {
    /* This would be called from the mouse interrupt handler */
    /* For now, we use polling in mouse_update() */
}

/* Update mouse state from data port */
void mouse_update(void) {
    /* Check if data is available */
    uint8_t status = inb(0x64);
    if (!(status & 0x01)) {
        return; /* No data available */
    }
    
    /* Read mouse packet (3 bytes) */
    uint8_t byte1 = inb(0x60);
    uint8_t byte2 = inb(0x60);
    uint8_t byte3 = inb(0x60);
    
    /* Parse button states */
    mouse.left_button = (byte1 & 0x01) ? 1 : 0;
    mouse.right_button = (byte1 & 0x02) ? 1 : 0;
    mouse.middle_button = (byte1 & 0x04) ? 1 : 0;
    
    /* Parse movement (signed 9-bit) */
    int8_t dx = (int8_t)byte2;
    int8_t dy = (int8_t)byte3;
    
    /* Update position */
    mouse.x += dx;
    mouse.y -= dy; /* Mouse Y is inverted */
    
    /* Clamp to screen bounds */
    if (mouse.x < 0) mouse.x = 0;
    if (mouse.y < 0) mouse.y = 0;
    /* Note: We don't have access to fb.width/height here, 
     * so we'll clamp in main.c where we have access to graphics */
}

/* Draw mouse cursor */
void draw_mouse_cursor(void) {
    /* Draw a simple white cursor */
    extern void draw_rect(int x, int y, int width, int height, uint32_t color);
    draw_rect(mouse.x, mouse.y, 10, 10, 0xFFFFFF);
    draw_rect(mouse.x + 10, mouse.y + 10, 5, 5, 0xFFFFFF);
}

/* Check if mouse is inside a button */
int mouse_in_button(int bx, int by, int bw, int bh) {
    return (mouse.x >= bx && mouse.x < bx + bw &&
            mouse.y >= by && mouse.y < by + bh);
}

/* Get mouse state */
mouse_state_t* mouse_get_state(void) {
    return &mouse;
}
