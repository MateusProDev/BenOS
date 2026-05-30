// BenOS PS/2 Keyboard Driver
// Optimized keyboard input handling
#include "benos.h"

// US QWERTY keyboard layout (scancode to ASCII)
static const char scancode_to_ascii[128] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '-',
    0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Shift state
static uint8_t shift_pressed = 0;

// Initialize keyboard driver
void init_keyboard(void) {
    // Clear keyboard state
    memset(keyboard_state, 0, sizeof(keyboard_state));
    shift_pressed = 0;
}

// Read key from keyboard
uint8_t keyboard_read_key(void) {
    // Wait for key
    while (!(inb(PS2_STATUS_PORT) & 1));
    
    // Read scancode
    uint8_t scancode = inb(PS2_DATA_PORT);
    
    return scancode;
}

// Update keyboard state
void keyboard_update_state(void) {
    // Check if data is available
    if (!(inb(PS2_STATUS_PORT) & 1)) {
        return;
    }
    
    // Read scancode
    uint8_t scancode = inb(PS2_DATA_PORT);
    
    // Check for key release (high bit set)
    if (scancode & 0x80) {
        // Key released
        scancode &= 0x7F;
        keyboard_state[scancode] = 0;
        
        // Check for shift release
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = 0;
        }
    } else {
        // Key pressed
        keyboard_state[scancode] = 1;
        
        // Check for shift press
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = 1;
        }
    }
}
