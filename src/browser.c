/* BenOS - Simple Web Browser
 * Very basic HTTP browser that shows raw HTML content
 */

#include "benos.h"

/* ==================== BROWSER STATE ==================== */
#define BROWSER_MAX_URL 256
#define BROWSER_MAX_CONTENT 8192

typedef struct {
    int active;
    char url[BROWSER_MAX_URL];
    char content[BROWSER_MAX_CONTENT];
    uint32_t content_len;
    int loading;
    int error;
    char error_msg[256];
} browser_state_t;

static browser_state_t browser = {0};

/* ==================== BROWSER INITIALIZATION ==================== */
void browser_init(void) {
    memset(&browser, 0, sizeof(browser_state_t));
    strcpy(browser.url, "http://example.com");
    browser.active = 0;
}

/* ==================== BROWSER RENDERING ==================== */
void browser_render(void) {
    if (!browser.active) return;
    
    /* Draw background */
    draw_section_background(5); /* Browser background */
    
    /* Draw title */
    draw_string(300, 20, "BenOS Browser", 0xFFFFFF);
    
    /* Draw URL bar */
    draw_rect(50, 50, 700, 40, 0x333333);
    draw_string(60, 65, "URL: ", 0xFFFFFF);
    draw_string(120, 65, browser.url, 0x00FF00);
    
    /* Draw content area */
    draw_rect(50, 100, 700, 450, 0x111111);
    
    /* Draw content */
    if (browser.loading) {
        draw_string(350, 300, "Carregando...", 0xFFFF00);
    } else if (browser.error) {
        draw_string(300, 300, "Erro: ", 0xFF0000);
        draw_string(360, 300, browser.error_msg, 0xFF0000);
    } else if (browser.content_len > 0) {
        /* Show raw HTML content */
        int x = 60;
        int y = 120;
        int line_height = 16;
        
        for (uint32_t i = 0; i < browser.content_len && y < 540; i++) {
            if (browser.content[i] == '\n') {
                y += line_height;
                x = 60;
            } else if (browser.content[i] == '\r') {
                /* Skip */
            } else if (browser.content[i] >= 32 && browser.content[i] <= 126) {
                if (x < 740) {
                    char str[2] = {browser.content[i], 0};
                    draw_string(x, y, str, 0xFFFFFF);
                    x += 8;
                } else {
                    y += line_height;
                    x = 60;
                }
            }
        }
    } else {
        draw_string(300, 300, "Nenhum conteudo", 0x888888);
    }
    
    /* Draw instructions */
    draw_string(50, 570, "Pressione ENTER para carregar, ESC para voltar", 0xAAAAAA);
    
    /* Draw status bar */
    draw_status_bar();
    
    /* Draw mouse cursor */
    draw_mouse_cursor();
}

/* ==================== BROWSER INPUT ==================== */
void browser_input(char c) {
    if (!browser.active) return;
    
    if (c == '\n') {
        /* Load URL */
        browser.loading = 1;
        browser.error = 0;
        browser.content_len = 0;
        
        /* Parse URL */
        char host[256];
        char path[256];
        
        /* Simple URL parser - assumes http:// */
        if (strncmp(browser.url, "http://", 7) == 0) {
            const char* url_start = browser.url + 7;
            const char* slash = strchr(url_start, '/');
            
            if (slash) {
                int host_len = slash - url_start;
                memcpy(host, url_start, host_len);
                host[host_len] = 0;
                strcpy(path, slash);
            } else {
                strcpy(host, url_start);
                strcpy(path, "/");
            }
        } else {
            strcpy(browser.error_msg, "URL invalida (use http://)");
            browser.error = 1;
            browser.loading = 0;
            return;
        }
        
        /* Resolve hostname */
        uint32_t ip = dns_resolve(host);
        if (ip == 0) {
            strcpy(browser.error_msg, "DNS falhou");
            browser.error = 1;
            browser.loading = 0;
            return;
        }
        
        /* Make HTTP request */
        int result = http_get(host, path, browser.content, BROWSER_MAX_CONTENT - 1);
        if (result < 0) {
            strcpy(browser.error_msg, "HTTP falhou");
            browser.error = 1;
            browser.loading = 0;
            return;
        }
        
        browser.content_len = strlen(browser.content);
        browser.loading = 0;
        
    } else if (c == 0x08) { /* Backspace */
        int len = strlen(browser.url);
        if (len > 0) {
            browser.url[len - 1] = 0;
        }
    } else if (c == 0x1B) { /* ESC */
        browser.active = 0;
    } else if (c >= 32 && c <= 126) {
        int len = strlen(browser.url);
        if (len < BROWSER_MAX_URL - 1) {
            browser.url[len] = c;
            browser.url[len + 1] = 0;
        }
    }
}

/* ==================== BROWSER ACTIVATION ==================== */
void browser_activate(void) {
    browser.active = 1;
    browser.loading = 0;
    browser.error = 0;
    browser.content_len = 0;
}

void browser_deactivate(void) {
    browser.active = 0;
}

int browser_is_active(void) {
    return browser.active;
}
