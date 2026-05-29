/* BenOS - DHCP Client
 * Implements DHCP client for automatic IP configuration
 */

#include "benos.h"

/* ==================== DHCP PROTOCOL ==================== */
#define DHCP_SERVER_PORT 67
#define DHCP_CLIENT_PORT 68
#define DHCP_MAGIC_COOKIE 0x63825363

typedef struct {
    uint8_t op;          /* Message op code / message type */
    uint8_t htype;       /* Hardware address type */
    uint8_t hlen;        /* Hardware address length */
    uint8_t hops;        /* Hops */
    uint32_t xid;        /* Transaction ID */
    uint16_t secs;       /* Seconds elapsed */
    uint16_t flags;      /* Bootp flags */
    uint32_t ciaddr;     /* Client IP address */
    uint32_t yiaddr;     /* 'your' (client) IP address */
    uint32_t siaddr;     /* IP address of next server */
    uint32_t giaddr;     /* Relay agent IP address */
    uint8_t chaddr[16];  /* Client hardware address */
    uint8_t sname[64];   /* Optional server host name */
    uint8_t file[128];   /* Boot file name */
    uint32_t magic;      /* Magic cookie */
    uint8_t options[312]; /* Optional parameters */
} __attribute__((packed)) dhcp_packet_t;

/* DHCP message types */
#define DHCP_DISCOVER 1
#define DHCP_OFFER    2
#define DHCP_REQUEST  3
#define DHCP_DECLINE  4
#define DHCP_ACK      5
#define DHCP_NAK      6
#define DHCP_RELEASE 7

/* DHCP options */
#define DHCP_OPTION_SUBNET_MASK    1
#define DHCP_OPTION_ROUTER         3
#define DHCP_OPTION_DNS_SERVER     6
#define DHCP_OPTION_REQUESTED_IP  50
#define DHCP_OPTION_MESSAGE_TYPE   53
#define DHCP_OPTION_SERVER_ID      54
#define DHCP_OPTION_PARAM_REQUEST 55
#define DHCP_OPTION_END            255

/* DHCP state */
static uint32_t dhcp_transaction_id = 0;
static uint32_t dhcp_server_ip = 0;
static uint32_t dhcp_requested_ip = 0;
static int dhcp_completed = 0;

/* Add DHCP option */
static void dhcp_add_option(uint8_t* options, uint8_t type, const uint8_t* data, uint8_t len) {
    static int offset = 0;
    
    if (type == DHCP_OPTION_END) {
        options[offset++] = DHCP_OPTION_END;
        return;
    }
    
    options[offset++] = type;
    options[offset++] = len;
    for (int i = 0; i < len; i++) {
        options[offset++] = data[i];
    }
}

/* Send DHCP discover */
static void dhcp_send_discover(void) {
    dhcp_packet_t packet;
    memset(&packet, 0, sizeof(packet));
    
    packet.op = 1; /* BOOTREQUEST */
    packet.htype = 1; /* Ethernet */
    packet.hlen = 6;
    packet.hops = 0;
    packet.xid = dhcp_transaction_id++;
    packet.secs = 0;
    packet.flags = 0x8000; /* Broadcast */
    packet.ciaddr = 0;
    packet.yiaddr = 0;
    packet.siaddr = 0;
    packet.giaddr = 0;
    
    /* Copy MAC address */
    extern uint8_t my_mac[6];
    memcpy(packet.chaddr, my_mac, 6);
    
    packet.magic = DHCP_MAGIC_COOKIE;
    
    /* Add options */
    int option_offset = 0;
    packet.options[option_offset++] = DHCP_OPTION_MESSAGE_TYPE;
    packet.options[option_offset++] = 1;
    packet.options[option_offset++] = DHCP_DISCOVER;
    
    packet.options[option_offset++] = DHCP_OPTION_PARAM_REQUEST;
    packet.options[option_offset++] = 4;
    packet.options[option_offset++] = DHCP_OPTION_SUBNET_MASK;
    packet.options[option_offset++] = DHCP_OPTION_ROUTER;
    packet.options[option_offset++] = DHCP_OPTION_DNS_SERVER;
    
    packet.options[option_offset++] = DHCP_OPTION_END;
    
    /* Send via UDP broadcast */
    udp_send(0xFFFFFFFF, DHCP_SERVER_PORT, DHCP_CLIENT_PORT, 
             (uint8_t*)&packet, sizeof(packet));
}

/* Send DHCP request */
static void dhcp_send_request(uint32_t server_ip, uint32_t requested_ip) {
    dhcp_packet_t packet;
    memset(&packet, 0, sizeof(packet));
    
    packet.op = 1; /* BOOTREQUEST */
    packet.htype = 1; /* Ethernet */
    packet.hlen = 6;
    packet.hops = 0;
    packet.xid = dhcp_transaction_id++;
    packet.secs = 0;
    packet.flags = 0x8000; /* Broadcast */
    packet.ciaddr = 0;
    packet.yiaddr = 0;
    packet.siaddr = 0;
    packet.giaddr = 0;
    
    /* Copy MAC address */
    extern uint8_t my_mac[6];
    memcpy(packet.chaddr, my_mac, 6);
    
    packet.magic = DHCP_MAGIC_COOKIE;
    
    /* Add options */
    int option_offset = 0;
    packet.options[option_offset++] = DHCP_OPTION_MESSAGE_TYPE;
    packet.options[option_offset++] = 1;
    packet.options[option_offset++] = DHCP_REQUEST;
    
    packet.options[option_offset++] = DHCP_OPTION_SERVER_ID;
    packet.options[option_offset++] = 4;
    memcpy(packet.options + option_offset, &server_ip, 4);
    option_offset += 4;
    
    packet.options[option_offset++] = DHCP_OPTION_REQUESTED_IP;
    packet.options[option_offset++] = 4;
    memcpy(packet.options + option_offset, &requested_ip, 4);
    option_offset += 4;
    
    packet.options[option_offset++] = DHCP_OPTION_END;
    
    /* Send via UDP broadcast */
    udp_send(0xFFFFFFFF, DHCP_SERVER_PORT, DHCP_CLIENT_PORT, 
             (uint8_t*)&packet, sizeof(packet));
}

/* Parse DHCP options */
static void dhcp_parse_options(const uint8_t* options, uint8_t* msg_type, 
                               uint32_t* server_id, uint32_t* subnet_mask,
                               uint32_t* router, uint32_t* dns_server) {
    int offset = 0;
    
    while (options[offset] != DHCP_OPTION_END && offset < 312) {
        uint8_t type = options[offset++];
        uint8_t len = options[offset++];
        
        switch (type) {
            case DHCP_OPTION_MESSAGE_TYPE:
                *msg_type = options[offset];
                break;
            case DHCP_OPTION_SERVER_ID:
                memcpy(server_id, options + offset, 4);
                break;
            case DHCP_OPTION_SUBNET_MASK:
                memcpy(subnet_mask, options + offset, 4);
                break;
            case DHCP_OPTION_ROUTER:
                memcpy(router, options + offset, 4);
                break;
            case DHCP_OPTION_DNS_SERVER:
                memcpy(dns_server, options + offset, 4);
                break;
        }
        
        offset += len;
    }
}

/* Process DHCP response */
static void dhcp_process_response(const uint8_t* data, uint32_t len) {
    if (len < sizeof(dhcp_packet_t)) return;
    
    dhcp_packet_t* packet = (dhcp_packet_t*)data;
    
    if (packet->magic != DHCP_MAGIC_COOKIE) return;
    
    uint8_t msg_type = 0;
    uint32_t server_id = 0;
    uint32_t subnet_mask = 0;
    uint32_t router = 0;
    uint32_t dns_server = 0;
    
    dhcp_parse_options(packet->options, &msg_type, &server_id, &subnet_mask, &router, &dns_server);
    
    switch (msg_type) {
        case DHCP_OFFER:
            dhcp_server_ip = server_id;
            dhcp_requested_ip = packet->yiaddr;
            dhcp_send_request(server_id, packet->yiaddr);
            break;
            
        case DHCP_ACK:
            my_ip = packet->yiaddr;
            subnet_mask = subnet_mask;
            gateway_ip = router;
            dhcp_completed = 1;
            break;
            
        case DHCP_NAK:
            /* Try again */
            dhcp_send_discover();
            break;
    }
}

/* DHCP request (main entry point) */
void dhcp_request(void) {
    dhcp_completed = 0;
    dhcp_transaction_id = csprng_u32();
    
    /* Bind DHCP client port */
    udp_bind(DHCP_CLIENT_PORT);
    
    /* Send discover */
    dhcp_send_discover();
    
    /* Wait for response (in real implementation, this would be async) */
    /* For now, this is a placeholder */
}

/* Get assigned IP */
uint32_t dhcp_get_ip(void) {
    return my_ip;
}
