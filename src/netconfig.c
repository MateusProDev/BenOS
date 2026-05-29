/* BenOS - Network Configuration Interface
 * Simple GUI for network configuration
 */

#include "benos.h"

/* ==================== NETWORK CONFIG STATE ==================== */
typedef struct {
    int active;
    char ip_address[16];
    char gateway[16];
    char dns[16];
    char subnet[16];
    int dhcp_enabled;
    int tor_enabled;
    char tor_proxy[16];
    uint16_t tor_port;
} netconfig_state_t;

static netconfig_state_t netconfig = {0};

/* ==================== NETWORK CONFIG INITIALIZATION ==================== */
void netconfig_init(void) {
    memset(&netconfig, 0, sizeof(netconfig_state_t));
    
    /* Set defaults */
    strcpy(netconfig.ip_address, "0.0.0.0");
    strcpy(netconfig.gateway, "0.0.0.0");
    strcpy(netconfig.dns, "8.8.8.8");
    strcpy(netconfig.subnet, "255.255.255.0");
    netconfig.dhcp_enabled = 1;
    netconfig.tor_enabled = 0;
    strcpy(netconfig.tor_proxy, "127.0.0.1");
    netconfig.tor_port = 9050;
    
    netconfig.active = 0;
}

/* ==================== NETWORK CONFIG RENDERING ==================== */
void netconfig_render(void) {
    if (!netconfig.active) return;
    
    /* Draw background */
    draw_section_background(4); /* Netconfig background */
    
    /* Draw title */
    draw_string(300, 30, "Configuracao de Rede", 0xFFFFFF);
    
    /* Draw IP configuration */
    draw_string(50, 100, "Endereco IP: ", 0xFFFFFF);
    draw_string(200, 100, netconfig.ip_address, 0x00FF00);
    
    draw_string(50, 130, "Gateway: ", 0xFFFFFF);
    draw_string(200, 130, netconfig.gateway, 0x00FF00);
    
    draw_string(50, 160, "DNS: ", 0xFFFFFF);
    draw_string(200, 160, netconfig.dns, 0x00FF00);
    
    draw_string(50, 190, "Subnet Mask: ", 0xFFFFFF);
    draw_string(200, 190, netconfig.subnet, 0x00FF00);
    
    /* Draw DHCP status */
    draw_string(50, 240, "DHCP: ", 0xFFFFFF);
    draw_string(150, 240, netconfig.dhcp_enabled ? "ATIVO" : "INATIVO", 
               netconfig.dhcp_enabled ? 0x00FF00 : 0xFF0000);
    
    /* Draw Tor configuration */
    draw_string(50, 290, "Tor Proxy: ", 0xFFFFFF);
    draw_string(200, 290, netconfig.tor_proxy, 0x00FF00);
    
    draw_string(50, 320, "Tor Port: ", 0xFFFFFF);
    char port_str[8];
    sprintf(port_str, "%d", netconfig.tor_port);
    draw_string(200, 320, port_str, 0x00FF00);
    
    draw_string(50, 350, "Tor: ", 0xFFFFFF);
    draw_string(150, 350, netconfig.tor_enabled ? "ATIVO" : "INATIVO", 
               netconfig.tor_enabled ? 0x00FF00 : 0xFF0000);
    
    /* Draw instructions */
    draw_string(50, 450, "Pressione:", 0xFFFFFF);
    draw_string(50, 470, "D - Toggle DHCP", 0xAAAAAA);
    draw_string(50, 490, "T - Toggle Tor", 0xAAAAAA);
    draw_string(50, 510, "R - Request DHCP", 0xAAAAAA);
    draw_string(50, 530, "ESC - Voltar", 0xAAAAAA);
    
    /* Draw status bar */
    draw_status_bar();
    
    /* Draw mouse cursor */
    draw_mouse_cursor();
}

/* ==================== NETWORK CONFIG INPUT ==================== */
void netconfig_input(char c) {
    if (!netconfig.active) return;
    
    switch (c) {
        case 'd':
        case 'D':
            netconfig.dhcp_enabled = !netconfig.dhcp_enabled;
            break;
        case 't':
        case 'T':
            netconfig.tor_enabled = !netconfig.tor_enabled;
            break;
        case 'r':
        case 'R':
            if (netconfig.dhcp_enabled) {
                dhcp_request();
            }
            break;
        case 0x1B: /* ESC */
            netconfig.active = 0;
            break;
    }
}

/* ==================== NETWORK CONFIG ACTIVATION ==================== */
void netconfig_activate(void) {
    netconfig.active = 1;
    
    /* Update from current network state */
    uint8_t* ip = (uint8_t*)&my_ip;
    sprintf(netconfig.ip_address, "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    
    uint8_t* gw = (uint8_t*)&gateway_ip;
    sprintf(netconfig.gateway, "%d.%d.%d.%d", gw[0], gw[1], gw[2], gw[3]);
}

void netconfig_deactivate(void) {
    netconfig.active = 0;
}

int netconfig_is_active(void) {
    return netconfig.active;
}

/* ==================== NETWORK CONFIG GETTERS ==================== */
int netconfig_get_dhcp_enabled(void) {
    return netconfig.dhcp_enabled;
}

int netconfig_get_tor_enabled(void) {
    return netconfig.tor_enabled;
}

uint32_t netconfig_get_tor_proxy(void) {
    /* Parse IP address */
    uint32_t ip = 0;
    sscanf(netconfig.tor_proxy, "%hhu.%hhu.%hhu.%hhu", 
           (uint8_t*)&ip + 3, (uint8_t*)&ip + 2, (uint8_t*)&ip + 1, (uint8_t*)&ip);
    return ip;
}

uint16_t netconfig_get_tor_port(void) {
    return netconfig.tor_port;
}
