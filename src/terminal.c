/* BenOS - Terminal Emulator
 * Basic terminal with shell commands
 */

#include "benos.h"

/* ==================== TERMINAL STATE ==================== */
#define TERMINAL_MAX_CMD 256
#define TERMINAL_MAX_HISTORY 16
#define TERMINAL_OUTPUT_SIZE 4096

typedef struct {
    char input[TERMINAL_MAX_CMD];
    int input_pos;
    char output[TERMINAL_OUTPUT_SIZE];
    int output_pos;
    char history[TERMINAL_MAX_HISTORY][TERMINAL_MAX_CMD];
    int history_count;
    int history_index;
    int active;
} terminal_state_t;

static terminal_state_t terminal = {0};

/* ==================== TERMINAL INITIALIZATION ==================== */
void terminal_init(void) {
    memset(&terminal, 0, sizeof(terminal_state_t));
    terminal.active = 1;
    
    /* Print welcome message */
    terminal_print("BenOS Terminal v1.0\n");
    terminal_print("Type 'help' for available commands\n");
    terminal_print("\n");
}

/* ==================== TERMINAL OUTPUT ==================== */
void terminal_print(const char* text) {
    int len = 0;
    while (text[len] && terminal.output_pos < TERMINAL_OUTPUT_SIZE - 1) {
        terminal.output[terminal.output_pos++] = text[len++];
    }
    terminal.output[terminal.output_pos] = 0;
}

void terminal_printf(const char* format, ...) {
    /* Simple printf implementation */
    char buffer[512];
    va_list args;
    va_start(args, format);
    /* vsprintf(buffer, format, args); */ /* Need vsprintf implementation */
    va_end(args);
    terminal_print(buffer);
}

/* ==================== TERMINAL INPUT ==================== */
void terminal_input(char c) {
    if (!terminal.active) return;
    
    if (c == '\n') {
        terminal.input[terminal.input_pos] = 0;
        terminal_print("> ");
        terminal_print(terminal.input);
        terminal_print("\n");
        
        /* Add to history */
        if (terminal.input_pos > 0) {
            if (terminal.history_count < TERMINAL_MAX_HISTORY) {
                memcpy(terminal.history[terminal.history_count], 
                       terminal.input, TERMINAL_MAX_CMD);
                terminal.history_count++;
            }
        }
        
        /* Execute command */
        terminal_execute(terminal.input);
        
        terminal.input_pos = 0;
        terminal.input[0] = 0;
        terminal_print("\n> ");
    } else if (c == 0x08) { /* Backspace */
        if (terminal.input_pos > 0) {
            terminal.input_pos--;
            terminal.input[terminal.input_pos] = 0;
        }
    } else if (c >= 32 && c <= 126) {
        if (terminal.input_pos < TERMINAL_MAX_CMD - 1) {
            terminal.input[terminal.input_pos++] = c;
            terminal.input[terminal.input_pos] = 0;
        }
    }
}

/* ==================== COMMAND EXECUTION ==================== */
void terminal_execute(const char* cmd) {
    if (strlen(cmd) == 0) return;
    
    /* Parse command */
    char command[64];
    char args[192];
    int cmd_len = 0;
    int arg_len = 0;
    int in_args = 0;
    
    for (int i = 0; cmd[i]; i++) {
        if (cmd[i] == ' ' && !in_args) {
            in_args = 1;
            command[cmd_len] = 0;
        } else if (cmd[i] != ' ') {
            if (!in_args) {
                if (cmd_len < 63) command[cmd_len++] = cmd[i];
            } else {
                if (arg_len < 191) args[arg_len++] = cmd[i];
            }
        }
    }
    
    command[cmd_len] = 0;
    args[arg_len] = 0;
    
    /* Execute command */
    if (strcmp(command, "help") == 0) {
        terminal_print("Available commands:\n");
        terminal_print("  help     - Show this help\n");
        terminal_print("  clear    - Clear terminal\n");
        terminal_print("  ping     - Ping a host (ping <ip>)\n");
        terminal_print("  ifconfig - Show network configuration\n");
        terminal_print("  dhcpc    - Request IP via DHCP\n");
        terminal_print("  dns      - Resolve hostname (dns <host>)\n");
        terminal_print("  http     - HTTP GET (http <host> <path>)\n");
        terminal_print("  tor      - Connect to Tor (tor <ip>)\n");
        terminal_print("  anon     - Toggle anonymity\n");
        terminal_print("  zero     - Execute zero trace\n");
        terminal_print("  ls       - List files\n");
        terminal_print("  cat      - Show file (cat <name>)\n");
        terminal_print("  exit     - Exit terminal\n");
    } else if (strcmp(command, "clear") == 0) {
        terminal.output_pos = 0;
        terminal.output[0] = 0;
        terminal_print("BenOS Terminal v1.0\n");
    } else if (strcmp(command, "ping") == 0) {
        terminal_print("Ping not implemented yet\n");
    } else if (strcmp(command, "ifconfig") == 0) {
        terminal_print("Network Configuration:\n");
        terminal_print("  IP: ");
        /* Print IP */
        uint8_t* ip = (uint8_t*)&my_ip;
        for (int i = 0; i < 4; i++) {
            char num[4];
            sprintf(num, "%d", ip[i]);
            terminal_print(num);
            if (i < 3) terminal_print(".");
        }
        terminal_print("\n");
        terminal_print("  Gateway: ");
        ip = (uint8_t*)&gateway_ip;
        for (int i = 0; i < 4; i++) {
            char num[4];
            sprintf(num, "%d", ip[i]);
            terminal_print(num);
            if (i < 3) terminal_print(".");
        }
        terminal_print("\n");
    } else if (strcmp(command, "dhcpc") == 0) {
        terminal_print("Requesting IP via DHCP...\n");
        dhcp_request();
        terminal_print("DHCP request sent\n");
    } else if (strcmp(command, "dns") == 0) {
        if (strlen(args) > 0) {
            terminal_print("Resolving ");
            terminal_print(args);
            terminal_print("...\n");
            uint32_t ip = dns_resolve(args);
            if (ip != 0) {
                terminal_print("IP: ");
                uint8_t* ip_bytes = (uint8_t*)&ip;
                for (int i = 0; i < 4; i++) {
                    char num[4];
                    sprintf(num, "%d", ip_bytes[i]);
                    terminal_print(num);
                    if (i < 3) terminal_print(".");
                }
                terminal_print("\n");
            } else {
                terminal_print("DNS resolution failed\n");
            }
        } else {
            terminal_print("Usage: dns <hostname>\n");
        }
    } else if (strcmp(command, "http") == 0) {
        terminal_print("HTTP GET not implemented in terminal yet\n");
        terminal_print("Use GUI for HTTP requests\n");
    } else if (strcmp(command, "tor") == 0) {
        terminal_print("Tor configuration not implemented in terminal yet\n");
        terminal_print("Use GUI for Tor configuration\n");
    } else if (strcmp(command, "anon") == 0) {
        extern int anonymity_enabled;
        anonymity_enabled = !anonym_enabled;
        if (anonym_enabled) {
            terminal_print("Anonymity: ENABLED\n");
            advanced_traffic_morphing();
        } else {
            terminal_print("Anonymity: DISABLED\n");
        }
    } else if (strcmp(command, "zero") == 0) {
        terminal_print("Executing zero trace...\n");
        execute_zero_trace();
        terminal_print("Zero trace complete\n");
    } else if (strcmp(command, "ls") == 0) {
        terminal_print("Files in GFS:\n");
        int count = gfs_list_files();
        for (int i = 0; i < GFS_MAX_FILES; i++) {
            gfs_file_entry_t* file = gfs_get_file(i);
            if (file) {
                terminal_print("  ");
                terminal_print(file->filename);
                terminal_print("\n");
            }
        }
        terminal_print("Total: ");
        char num[4];
        sprintf(num, "%d", count);
        terminal_print(num);
        terminal_print(" files\n");
    } else if (strcmp(command, "cat") == 0) {
        if (strlen(args) > 0) {
            terminal_print("File content not implemented yet\n");
        } else {
            terminal_print("Usage: cat <filename>\n");
        }
    } else if (strcmp(command, "exit") == 0) {
        terminal.active = 0;
        terminal_print("Exiting terminal...\n");
    } else {
        terminal_print("Unknown command: ");
        terminal_print(command);
        terminal_print("\n");
        terminal_print("Type 'help' for available commands\n");
    }
}

/* ==================== TERMINAL RENDERING ==================== */
void terminal_render(void) {
    if (!terminal.active) return;
    
    /* Draw terminal background */
    draw_section_background(3); /* Terminal background */
    
    /* Draw terminal window */
    draw_rect(50, 50, 700, 400, 0x000000);
    
    /* Draw terminal border */
    draw_rect(50, 50, 700, 400, 0xFFFFFF);
    
    /* Draw title */
    draw_string(350, 30, "BenOS Terminal", 0xFFFFFF);
    
    /* Draw output */
    int y = 60;
    int x = 60;
    for (int i = 0; i < terminal.output_pos && y < 440; i++) {
        if (terminal.output[i] == '\n') {
            y += 20;
            x = 60;
        } else {
            char str[2] = {terminal.output[i], 0};
            draw_string(x, y, str, 0x00FF00);
            x += 8;
        }
    }
    
    /* Draw input prompt */
    draw_string(60, y, "> ", 0x00FF00);
    
    /* Draw input */
    for (int i = 0; i < terminal.input_pos; i++) {
        char str[2] = {terminal.input[i], 0};
        draw_string(60 + 16 + i * 8, y, str, 0xFFFFFF);
    }
    
    /* Draw cursor */
    draw_rect(60 + 16 + terminal.input_pos * 8, y, 8, 16, 0xFFFFFF);
    
    /* Draw status bar */
    draw_status_bar();
    
    /* Draw mouse cursor */
    draw_mouse_cursor();
}

/* ==================== TERMINAL ACTIVATION ==================== */
void terminal_activate(void) {
    terminal.active = 1;
    terminal_print("Terminal activated\n");
    terminal_print("> ");
}

void terminal_deactivate(void) {
    terminal.active = 0;
}

int terminal_is_active(void) {
    return terminal.active;
}
