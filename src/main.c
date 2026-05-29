/* BenOS - Main Kernel
 * Integrates all components: graphics, keyboard, mouse, GFS, zero trace
 * Implements the main GUI menu and event loop
 */

#include "benos.h"

/* External Stivale2 structure pointer from head.S */
extern uint64_t stivale2_struct_ptr;

/* GUI state */
static int current_menu = 0; /* 0 = main menu, 1 = create file, 2 = list files, 3 = terminal, 4 = netconfig, 5 = browser */
static int selected_button = 0;
static int debug_mode = 0;
static int anonymity_enabled = 1; /* Anonymity enabled by default */
static int mouse_prev_left = 0; /* Previous left button state */

/* GUI buttons */
static button_t buttons[6];
static text_input_t filename_input;

/* File listing buffer */
static char file_list_buffer[4096];

/* Simple delay function */
void delay(uint32_t milliseconds) {
    uint64_t start = rdtsc();
    uint64_t end = start + (milliseconds * 1000000ULL); /* Approximate */
    while (rdtsc() < end);
}

/* String to integer conversion */
int atoi(const char* str) {
    int result = 0;
    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }
    return result;
}

/* Find Stivale2 tag by identifier */
static void* find_stivale2_tag(uint64_t tag_id) {
    struct stivale2_struct* stivale2 = (struct stivale2_struct*)stivale2_struct_ptr;
    
    /* Iterate through tags - tags are a linked list */
    uint64_t* current_tag = (uint64_t*)stivale2->tags;
    
    while (current_tag != NULL) {
        if (current_tag[0] == tag_id) {
            return (void*)current_tag;
        }
        current_tag = (uint64_t*)current_tag[1]; /* Next pointer */
    }
    
    return NULL;
}

/* Initialize GUI buttons */
static void init_gui_buttons(void) {
    /* Button 1: Terminal (Gray) */
    buttons[0].x = 100;
    buttons[0].y = 200;
    buttons[0].width = 200;
    buttons[0].height = 60;
    buttons[0].color_normal = 0x808080;
    buttons[0].color_hover = 0xA0A0A0;
    buttons[0].text = "1. Terminal";
    buttons[0].selected = 0;
    
    /* Button 2: Navegador (Blue) */
    buttons[1].x = 350;
    buttons[1].y = 200;
    buttons[1].width = 200;
    buttons[1].height = 60;
    buttons[1].color_normal = 0x0000AA;
    buttons[1].color_hover = 0x0000CC;
    buttons[1].text = "2. Navegador";
    buttons[1].selected = 0;
    
    /* Button 3: Rede (Cyan) */
    buttons[2].x = 100;
    buttons[2].y = 300;
    buttons[2].width = 200;
    buttons[2].height = 60;
    buttons[2].color_normal = 0x00AAAA;
    buttons[2].color_hover = 0x00CCCC;
    buttons[2].text = "3. Rede";
    buttons[2].selected = 0;
    
    /* Button 4: Anonimato (Purple) */
    buttons[3].x = 350;
    buttons[3].y = 300;
    buttons[3].width = 200;
    buttons[3].height = 60;
    buttons[3].color_normal = 0xAA00AA;
    buttons[3].color_hover = 0xCC00CC;
    buttons[3].text = "4. Anonimato";
    buttons[3].selected = 0;
    
    /* Button 5: Rastro Zero (Green) */
    buttons[4].x = 100;
    buttons[4].y = 400;
    buttons[4].width = 200;
    buttons[4].height = 60;
    buttons[4].color_normal = 0x00AA00;
    buttons[4].color_hover = 0x00CC00;
    buttons[4].text = "5. Rastro Zero";
    buttons[4].selected = 0;
    
    /* Button 6: Desligar (Red) */
    buttons[5].x = 350;
    buttons[5].y = 400;
    buttons[5].width = 200;
    buttons[5].height = 60;
    buttons[5].color_normal = 0xAA0000;
    buttons[5].color_hover = 0xCC0000;
    buttons[5].text = "6. Desligar";
    buttons[5].selected = 0;
    
    /* Initialize text input */
    filename_input.x = 100;
    filename_input.y = 400;
    filename_input.width = 450;
    filename_input.height = 40;
    memset(filename_input.buffer, 0, 256);
    filename_input.cursor_pos = 0;
    filename_input.active = 0;
}

/* Draw main menu */
static void draw_main_menu(void) {
    draw_section_background(0); /* Main menu background */
    draw_main_window();
    
    /* Draw title */
    draw_string(360, 150, "BenOS - Menu Principal", 0xFFFFFF);
    
    /* Draw buttons */
    for (int i = 0; i < 6; i++) {
        buttons[i].selected = (i == selected_button);
        draw_button(&buttons[i]);
    }
    
    /* Draw anonymity status */
    char anon_status[64];
    if (anonymity_enabled) {
        draw_string(100, 480, "Anonimato: ATIVO (Protecao Avancada)", 0x00FF00);
    } else {
        draw_string(100, 480, "Anonimato: INATIVO", 0xFF0000);
    }
    
    /* Draw instructions */
    draw_string(100, 500, "Use as teclas 1-6 ou clique para selecionar", 0xAAAAAA);
    draw_string(100, 520, "Pressione ENTER para confirmar", 0xAAAAAA);
    
    /* Draw debug info if enabled */
    if (debug_mode) {
        draw_string(10, 10, "DEBUG MODE ON - F12 to toggle", 0x00FF00);
    }
    
    /* Draw status bar */
    draw_status_bar();
    
    /* Draw mouse cursor */
    draw_mouse_cursor();
}

/* Draw create file dialog */
static void draw_create_file_dialog(void) {
    draw_section_background(1); /* Create file background */
    draw_main_window();
    
    /* Draw dialog title */
    draw_string(360, 150, "Criar Arquivo", 0xFFFFFF);
    
    /* Draw filename input */
    draw_text_input(&filename_input);
    
    /* Draw instructions */
    draw_string(100, 470, "Digite o nome e pressione ENTER para criar", 0xAAAAAA);
    draw_string(100, 490, "Pressione ESC para cancelar", 0xAAAAAA);
}

/* Draw file list */
static void draw_file_list(void) {
    draw_section_background(2); /* File list background */
    draw_main_window();
    
    /* Draw title */
    draw_string(360, 150, "Arquivos no Sistema", 0xFFFFFF);
    
    /* Draw file list */
    draw_string(100, 200, file_list_buffer, 0xFFFFFF);
    
    /* Draw instructions */
    draw_string(100, 470, "Pressione ESC para voltar", 0xAAAAAA);
    
    /* Draw status bar */
    draw_status_bar();
    
    /* Draw mouse cursor */
    draw_mouse_cursor();
}

/* Handle keyboard input for main menu */
static void handle_main_menu_input(char c) {
    if (c == '1') {
        selected_button = 0;
    } else if (c == '2') {
        selected_button = 1;
    } else if (c == '3') {
        selected_button = 2;
    } else if (c == '4') {
        selected_button = 3;
    } else if (c == '5') {
        selected_button = 4;
    } else if (c == '6') {
        selected_button = 5;
    } else if (c == '\n') {
        /* Execute selected action */
        switch (selected_button) {
            case 0: /* Terminal */
                current_menu = 3;
                terminal_init();
                terminal_activate();
                break;
            case 1: /* Navegador */
                current_menu = 5;
                browser_init();
                browser_activate();
                break;
            case 2: /* Rede */
                current_menu = 4;
                netconfig_init();
                netconfig_activate();
                break;
            case 3: /* Anonimato */
                anonymity_enabled = !anonymity_enabled;
                if (anonymity_enabled) {
                    draw_string(100, 200, "Anonimato ATIVADO", 0x00FF00);
                    advanced_traffic_morphing();
                } else {
                    draw_string(100, 200, "Anonimato DESATIVADO", 0xFF0000);
                }
                delay(1000);
                break;
            case 4: /* Rastro Zero */
                draw_string(100, 200, "Limpando rastros...", 0x00FF00);
                execute_zero_trace();
                draw_string(100, 220, "Rastros eliminados com sucesso!", 0x00FF00);
                delay(2000);
                break;
            case 5: /* Desligar */
                draw_string(100, 200, "Desligando...", 0xFF0000);
                delay(1000);
                /* Halt system */
                while (1) {
                    hlt();
                }
                break;
        }
    } else if (c == 0xFF) {
        /* F12 - Toggle debug mode */
        debug_mode = !debug_mode;
    }
}

/* Handle mouse input for main menu */
static void handle_main_menu_mouse(void) {
    mouse_state_t* mouse = mouse_get_state();
    
    /* Check for left button click */
    if (mouse->left_button && !mouse_prev_left) {
        /* Check which button was clicked */
        for (int i = 0; i < 6; i++) {
            if (mouse_in_button(buttons[i].x, buttons[i].y, buttons[i].width, buttons[i].height)) {
                selected_button = i;
                /* Execute action immediately on click */
                switch (i) {
                    case 0: /* Terminal */
                        current_menu = 3;
                        terminal_init();
                        terminal_activate();
                        break;
                    case 1: /* Navegador */
                        current_menu = 5;
                        browser_init();
                        browser_activate();
                        break;
                    case 2: /* Rede */
                        current_menu = 4;
                        netconfig_init();
                        netconfig_activate();
                        break;
                    case 3: /* Anonimato */
                        anonymity_enabled = !anonymity_enabled;
                        if (anonymity_enabled) {
                            draw_string(100, 200, "Anonimato ATIVADO", 0x00FF00);
                            advanced_traffic_morphing();
                        } else {
                            draw_string(100, 200, "Anonimato DESATIVADO", 0xFF0000);
                        }
                        delay(1000);
                        break;
                    case 4: /* Rastro Zero */
                        draw_string(100, 200, "Limpando rastros...", 0x00FF00);
                        execute_zero_trace();
                        draw_string(100, 220, "Rastros eliminados com sucesso!", 0x00FF00);
                        delay(2000);
                        break;
                    case 5: /* Desligar */
                        draw_string(100, 200, "Desligando...", 0xFF0000);
                        delay(1000);
                        while (1) {
                            hlt();
                        }
                        break;
                }
                break;
            }
        }
    }
    
    /* Update hover state */
    for (int i = 0; i < 6; i++) {
        if (mouse_in_button(buttons[i].x, buttons[i].y, buttons[i].width, buttons[i].height)) {
            selected_button = i;
        }
    }
    
    mouse_prev_left = mouse->left_button;
}

/* Handle keyboard input for create file dialog */
static void handle_create_file_input(char c) {
    if (c == '\n') {
        /* Create file */
        if (filename_input.buffer[0]) {
            char data[] = "Conteudo do arquivo BenOS\n";
            int result = gfs_create_file(filename_input.buffer, data, strlen(data));
            if (result == 0) {
                draw_string(100, 450, "Arquivo criado com sucesso!", 0x00FF00);
            } else {
                draw_string(100, 450, "Erro ao criar arquivo!", 0xFF0000);
            }
            delay(1000);
        }
        current_menu = 0;
        filename_input.active = 0;
    } else if (c == '\b') {
        /* Backspace */
        if (filename_input.cursor_pos > 0) {
            filename_input.cursor_pos--;
            filename_input.buffer[filename_input.cursor_pos] = 0;
        }
    } else if (c == 0x1B) {
        /* ESC - Cancel */
        current_menu = 0;
        filename_input.active = 0;
    } else if (c >= 32 && c <= 126) {
        /* Printable character */
        if (filename_input.cursor_pos < 255) {
            filename_input.buffer[filename_input.cursor_pos++] = c;
            filename_input.buffer[filename_input.cursor_pos] = 0;
        }
    }
}

/* Handle keyboard input for file list */
static void handle_file_list_input(char c) {
    if (c == 0x1B) {
        /* ESC - Back to main menu */
        current_menu = 0;
    }
}

/* Handle keyboard input for terminal */
static void handle_terminal_input(char c) {
    if (c == 0x1B) {
        /* ESC - Exit terminal */
        terminal_deactivate();
        current_menu = 0;
    } else {
        terminal_input(c);
    }
}

/* Handle keyboard input for netconfig */
static void handle_netconfig_input(char c) {
    if (c == 0x1B) {
        /* ESC - Exit netconfig */
        netconfig_deactivate();
        current_menu = 0;
    } else {
        netconfig_input(c);
    }
}

/* Handle keyboard input for browser */
static void handle_browser_input(char c) {
    if (c == 0x1B) {
        /* ESC - Exit browser */
        browser_deactivate();
        current_menu = 0;
    } else {
        browser_input(c);
    }
}

/* Main kernel entry point */
void kernel_main(void) {
    /* Find Stivale2 tags */
    struct stivale2_struct* stivale2 = (struct stivale2_struct*)stivale2_struct_ptr;
    struct stivale2_struct_tag_framebuffer* fb_tag = 
        (struct stivale2_struct_tag_framebuffer*)find_stivale2_tag(0x506461d653432053);
    struct stivale2_struct_tag_module* module_tag = 
        (struct stivale2_struct_tag_module*)find_stivale2_tag(0x4D6472637446496C);
    
    /* Initialize graphics */
    init_graphics(fb_tag);
    
    /* Initialize keyboard */
    init_keyboard();
    
    /* Initialize mouse */
    init_mouse();
    
    /* Initialize GFS with disk image module */
    if (module_tag && module_tag->module_count > 0) {
        struct stivale2_module* module = (struct stivale2_module*)module_tag->modules;
        gfs_set_disk_image((uint8_t*)(uint64_t)module->begin, 
                          module->end - module->begin);
    }
    
    /* Initialize GFS */
    gfs_init();
    
    /* Initialize network stack */
    init_network();
    
    /* Initialize virtio network driver */
    if (virtio_net_init() == 0) {
        /* Get MAC from virtio */
        uint8_t virtio_mac[6];
        virtio_net_get_mac(virtio_mac);
        
        /* Request IP via DHCP */
        dhcp_request();
    }
    
    /* Initialize anonymity layer */
    init_anonymity_layer();
    
    /* Initialize GUI */
    init_gui_buttons();
    
    /* Main event loop */
    while (1) {
        /* Draw current menu */
        if (current_menu == 0) {
            draw_main_menu();
        } else if (current_menu == 1) {
            draw_create_file_dialog();
        } else if (current_menu == 2) {
            draw_file_list();
        } else if (current_menu == 3) {
            terminal_render();
        } else if (current_menu == 4) {
            netconfig_render();
        } else if (current_menu == 5) {
            browser_render();
        }
        
        /* Handle keyboard input */
        char c = keyboard_get_char();
        if (c) {
            if (current_menu == 0) {
                handle_main_menu_input(c);
            } else if (current_menu == 1) {
                handle_create_file_input(c);
            } else if (current_menu == 2) {
                handle_file_list_input(c);
            } else if (current_menu == 3) {
                handle_terminal_input(c);
            } else if (current_menu == 4) {
                handle_netconfig_input(c);
            } else if (current_menu == 5) {
                handle_browser_input(c);
            }
        }
        
        /* Handle mouse input */
        mouse_update();
        if (current_menu == 0) {
            handle_main_menu_mouse();
        }
        
        /* Small delay to prevent CPU hogging */
        delay(10);
    }
}
