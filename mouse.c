// BenOS PS/2 Mouse Driver
// Optimized mouse input handling with 3-byte packets
#include "benos.h"

// Mouse packet buffer
static mouse_packet_t mouse_packet;

// Packet state
static uint8_t packet_phase = 0;

// Initialize mouse driver
void init_mouse(void) {
    // Reset mouse state
    mouse_pos.x = SCREEN_WIDTH / 2;
    mouse_pos.y = SCREEN_HEIGHT / 2;
    mouse_buttons = 0;
    packet_phase = 0;
    
    // Send mouse reset command
    outb(PS2_DATA_PORT, 0xFF);
    
    // Wait for ACK
    while (inb(PS2_DATA_PORT) != 0xFA);
    
    // Enable mouse
    outb(PS2_DATA_PORT, 0xF4);
    
    // Wait for ACK
    while (inb(PS2_DATA_PORT) != 0xFA);
}

// Update mouse state
void mouse_update(void) {
    // Check if data is available
    if (!(inb(PS2_STATUS_PORT) & 1)) {
        return;
    }
    
    // Read byte
    uint8_t data = inb(PS2_DATA_PORT);
    
    // Check if this is mouse data (bit 4 of status port)
    if (!(inb(PS2_STATUS_PORT) & 0x20)) {
        return; // Not mouse data
    }
    
    // Process packet based on phase
    switch (packet_phase) {
        case 0:
            // First byte: buttons and sign bits
            mouse_packet.buttons = data & 0x07;
            packet_phase = 1;
            break;
            
        case 1:
            // Second byte: X delta
            mouse_packet.x_delta = (int8_t)data;
            packet_phase = 2;
            break;
            
        case 2:
            // Third byte: Y delta
            mouse_packet.y_delta = (int8_t)data;
            packet_phase = 0;
            
            // Update mouse position
            mouse_pos.x += mouse_packet.x_delta;
            mouse_pos.y -= mouse_packet.y_delta; // Y is inverted
            
            // Clamp to screen bounds
            if (mouse_pos.x < 0) mouse_pos.x = 0;
            if (mouse_pos.x >= SCREEN_WIDTH) mouse_pos.x = SCREEN_WIDTH - 1;
            if (mouse_pos.y < 0) mouse_pos.y = 0;
            if (mouse_pos.y >= SCREEN_HEIGHT) mouse_pos.y = SCREEN_HEIGHT - 1;
            
            // Update buttons
            mouse_buttons = mouse_packet.buttons;
            break;
    }
}

// Get mouse position
point_t mouse_get_position(void) {
    return mouse_pos;
}

// Get mouse buttons
uint8_t mouse_get_buttons(void) {
    return mouse_buttons;
}
