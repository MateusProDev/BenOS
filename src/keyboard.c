/* BenOS - PS/2 Keyboard Driver
 * Handles keyboard input via port 0x60
 * Supports US QWERTY layout with shift modifier
 */

#include "benos.h"

/* Scancode to ASCII mapping (US QWERTY, no shift) */
const char scancode_to_ascii[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x00-0x0F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x10-0x1F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x20-0x2F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x30-0x3F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x40-0x4F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x50-0x5F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x60-0x6F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x70-0x7F */
};

/* Scancode to ASCII mapping with shift */
const char scancode_to_ascii_shift[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x00-0x0F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x10-0x1F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x20-0x2F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x30-0x3F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x40-0x4F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x50-0x5F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x60-0x6F */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* 0x70-0x7F */
};

/* Initialize scancode tables (set up in init_keyboard) */
static char scancode_table[128];
static char scancode_table_shift[128];

/* Keyboard state */
static keyboard_state_t kbd_state;

/* Initialize keyboard driver */
void init_keyboard(void) {
    /* Initialize scancode tables (US QWERTY) */
    /* Row 1 */
    scancode_table[0x02] = '1'; scancode_table_shift[0x02] = '!';
    scancode_table[0x03] = '2'; scancode_table_shift[0x03] = '@';
    scancode_table[0x04] = '3'; scancode_table_shift[0x04] = '#';
    scancode_table[0x05] = '4'; scancode_table_shift[0x05] = '$';
    scancode_table[0x06] = '5'; scancode_table_shift[0x06] = '%';
    scancode_table[0x07] = '6'; scancode_table_shift[0x07] = '^';
    scancode_table[0x08] = '7'; scancode_table_shift[0x08] = '&';
    scancode_table[0x09] = '8'; scancode_table_shift[0x09] = '*';
    scancode_table[0x0A] = '9'; scancode_table_shift[0x0A] = '(';
    scancode_table[0x0B] = '0'; scancode_table_shift[0x0B] = ')';
    scancode_table[0x0C] = '-'; scancode_table_shift[0x0C] = '_';
    scancode_table[0x0D] = '='; scancode_table_shift[0x0D] = '+';
    
    /* Row 2 */
    scancode_table[0x10] = 'q'; scancode_table_shift[0x10] = 'Q';
    scancode_table[0x11] = 'w'; scancode_table_shift[0x11] = 'W';
    scancode_table[0x12] = 'e'; scancode_table_shift[0x12] = 'E';
    scancode_table[0x13] = 'r'; scancode_table_shift[0x13] = 'R';
    scancode_table[0x14] = 't'; scancode_table_shift[0x14] = 'T';
    scancode_table[0x15] = 'y'; scancode_table_shift[0x15] = 'Y';
    scancode_table[0x16] = 'u'; scancode_table_shift[0x16] = 'U';
    scancode_table[0x17] = 'i'; scancode_table_shift[0x17] = 'I';
    scancode_table[0x18] = 'o'; scancode_table_shift[0x18] = 'O';
    scancode_table[0x19] = 'p'; scancode_table_shift[0x19] = 'P';
    scancode_table[0x1A] = '['; scancode_table_shift[0x1A] = '{';
    scancode_table[0x1B] = ']'; scancode_table_shift[0x1B] = '}';
    
    /* Row 3 */
    scancode_table[0x1E] = 'a'; scancode_table_shift[0x1E] = 'A';
    scancode_table[0x1F] = 's'; scancode_table_shift[0x1F] = 'S';
    scancode_table[0x20] = 'd'; scancode_table_shift[0x20] = 'D';
    scancode_table[0x21] = 'f'; scancode_table_shift[0x21] = 'F';
    scancode_table[0x22] = 'g'; scancode_table_shift[0x22] = 'G';
    scancode_table[0x23] = 'h'; scancode_table_shift[0x23] = 'H';
    scancode_table[0x24] = 'j'; scancode_table_shift[0x24] = 'J';
    scancode_table[0x25] = 'k'; scancode_table_shift[0x25] = 'K';
    scancode_table[0x26] = 'l'; scancode_table_shift[0x26] = 'L';
    scancode_table[0x27] = ';'; scancode_table_shift[0x27] = ':';
    scancode_table[0x28] = '\''; scancode_table_shift[0x28] = '"';
    
    /* Row 4 */
    scancode_table[0x2C] = 'z'; scancode_table_shift[0x2C] = 'Z';
    scancode_table[0x2D] = 'x'; scancode_table_shift[0x2D] = 'X';
    scancode_table[0x2E] = 'c'; scancode_table_shift[0x2E] = 'C';
    scancode_table[0x2F] = 'v'; scancode_table_shift[0x2F] = 'V';
    scancode_table[0x30] = 'b'; scancode_table_shift[0x30] = 'B';
    scancode_table[0x31] = 'n'; scancode_table_shift[0x31] = 'N';
    scancode_table[0x32] = 'm'; scancode_table_shift[0x32] = 'M';
    scancode_table[0x33] = ','; scancode_table_shift[0x33] = '<';
    scancode_table[0x34] = '.'; scancode_table_shift[0x34] = '>';
    scancode_table[0x35] = '/'; scancode_table_shift[0x35] = '?';
    
    /* Special keys */
    scancode_table[0x39] = ' '; /* Space */
    
    /* Initialize keyboard state */
    kbd_state.head = 0;
    kbd_state.tail = 0;
    kbd_state.shift_pressed = 0;
    kbd_state.caps_lock = 0;
    
    /* Clear keyboard buffer */
    for (int i = 0; i < 256; i++) {
        kbd_state.buffer[i] = 0;
    }
}

/* Read scancode from keyboard (polling) */
char keyboard_read_scancode(void) {
    /* Check if data is available */
    uint8_t status = inb(0x64);
    if (!(status & 0x01)) {
        return 0; /* No data available */
    }
    
    /* Read scancode from data port */
    return inb(0x60);
}

/* Convert scancode to ASCII character */
char keyboard_get_char(void) {
    uint8_t scancode = keyboard_read_scancode();
    
    if (scancode == 0) {
        return 0; /* No key pressed */
    }
    
    /* Check for key release (high bit set) */
    if (scancode & 0x80) {
        scancode &= 0x7F;
        
        /* Handle special key releases */
        if (scancode == 0x2A || scancode == 0x36) { /* Left/Right Shift */
            kbd_state.shift_pressed = 0;
        }
        
        return 0; /* Key release, ignore */
    }
    
    /* Handle special key presses */
    if (scancode == 0x2A || scancode == 0x36) { /* Left/Right Shift */
        kbd_state.shift_pressed = 1;
        return 0;
    }
    
    if (scancode == 0x3A) { /* Caps Lock */
        kbd_state.caps_lock = !kbd_state.caps_lock;
        return 0;
    }
    
    if (scancode == 0x0E) { /* Backspace */
        return '\b';
    }
    
    if (scancode == 0x1C) { /* Enter */
        return '\n';
    }
    
    if (scancode == 0x01) { /* ESC */
        return 0x1B;
    }
    
    if (scancode == 0x3B) { /* F1 */
        return '1';
    }
    
    if (scancode == 0x3C) { /* F2 */
        return '2';
    }
    
    if (scancode == 0x3D) { /* F3 */
        return '3';
    }
    
    if (scancode == 0x3E) { /* F4 */
        return '4';
    }
    
    if (scancode == 0x58) { /* F12 (debug toggle) */
        return 0xFF;
    }
    
    /* Convert scancode to ASCII */
    char ascii;
    if (kbd_state.shift_pressed) {
        ascii = scancode_table_shift[scancode];
    } else {
        ascii = scancode_table[scancode];
    }
    
    /* Apply caps lock for letters */
    if (kbd_state.caps_lock && ascii >= 'a' && ascii <= 'z') {
        ascii = ascii - 'a' + 'A';
    } else if (kbd_state.caps_lock && ascii >= 'A' && ascii <= 'Z') {
        ascii = ascii - 'A' + 'a';
    }
    
    return ascii;
}

/* Handle keyboard interrupt (placeholder for future interrupt support) */
void keyboard_handle_interrupt(void) {
    /* This would be called from the keyboard interrupt handler */
    /* For now, we use polling in keyboard_get_char() */
}
