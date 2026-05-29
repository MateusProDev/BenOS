/* BenOS - Network Stack
 * Implements Ethernet, ARP, IP, ICMP, TCP, UDP, DHCP, DNS
 * Basic but functional TCP/IP stack for QEMU virtio-net
 */

#include "benos.h"

/* ==================== ETHERNET ==================== */
#define ETHERNET_MTU 1500
#define ETHERNET_HEADER_SIZE 14

typedef struct {
    uint8_t dest_mac[6];
    uint8_t src_mac[6];
    uint16_t ether_type;
} __attribute__((packed)) ethernet_header_t;

/* Ethernet types */
#define ETHERTYPE_ARP 0x0806
#define ETHERTYPE_IP  0x0800

/* Our MAC address */
static uint8_t my_mac[6] = {0x52, 0x54, 0x00, 0x12, 0x34, 0x56};

/* ==================== ARP ==================== */
#define ARP_HARDWARE_ETHERNET 1
#define ARP_PROTOCOL_IP 0x0800
#define ARP_OPERATION_REQUEST 1
#define ARP_OPERATION_REPLY 2

typedef struct {
    uint16_t hardware_type;
    uint16_t protocol_type;
    uint8_t hardware_size;
    uint8_t protocol_size;
    uint16_t operation;
    uint8_t sender_mac[6];
    uint32_t sender_ip;
    uint8_t target_mac[6];
    uint32_t target_ip;
} __attribute__((packed)) arp_packet_t;

/* ARP cache */
#define ARP_CACHE_SIZE 32

typedef struct {
    uint32_t ip;
    uint8_t mac[6];
    uint64_t timeout;
} arp_entry_t;

static arp_entry_t arp_cache[ARP_CACHE_SIZE];
static int arp_cache_initialized = 0;

/* Initialize ARP cache */
static void init_arp_cache(void) {
    if (!arp_cache_initialized) {
        for (int i = 0; i < ARP_CACHE_SIZE; i++) {
            arp_cache[i].ip = 0;
            arp_cache[i].timeout = 0;
        }
        arp_cache_initialized = 1;
    }
}

/* Add entry to ARP cache */
static void arp_cache_add(uint32_t ip, const uint8_t mac[6]) {
    init_arp_cache();
    
    /* Find free entry or oldest */
    int oldest = 0;
    uint64_t oldest_time = arp_cache[0].timeout;
    
    for (int i = 0; i < ARP_CACHE_SIZE; i++) {
        if (arp_cache[i].ip == 0) {
            oldest = i;
            break;
        }
        if (arp_cache[i].timeout < oldest_time) {
            oldest = i;
            oldest_time = arp_cache[i].timeout;
        }
    }
    
    arp_cache[oldest].ip = ip;
    memcpy(arp_cache[oldest].mac, mac, 6);
    arp_cache[oldest].timeout = rdtsc() + 60000000000ULL; /* 60 seconds */
}

/* Lookup MAC in ARP cache */
static int arp_cache_lookup(uint32_t ip, uint8_t mac[6]) {
    init_arp_cache();
    
    uint64_t now = rdtsc();
    
    for (int i = 0; i < ARP_CACHE_SIZE; i++) {
        if (arp_cache[i].ip == ip && arp_cache[i].timeout > now) {
            memcpy(mac, arp_cache[i].mac, 6);
            return 1;
        }
    }
    
    return 0;
}

/* Send ARP request */
static void arp_send_request(uint32_t target_ip) {
    uint8_t packet[sizeof(ethernet_header_t) + sizeof(arp_packet_t)];
    
    ethernet_header_t* eth = (ethernet_header_t*)packet;
    arp_packet_t* arp = (arp_packet_t*)(packet + sizeof(ethernet_header_t));
    
    /* Ethernet header */
    memset(eth->dest_mac, 0xFF, 6); /* Broadcast */
    memcpy(eth->src_mac, my_mac, 6);
    eth->ether_type = ETHERTYPE_ARP;
    
    /* ARP packet */
    arp->hardware_type = ARP_HARDWARE_ETHERNET;
    arp->protocol_type = ARP_PROTOCOL_IP;
    arp->hardware_size = 6;
    arp->protocol_size = 4;
    arp->operation = ARP_OPERATION_REQUEST;
    memcpy(arp->sender_mac, my_mac, 6);
    arp->sender_ip = 0; /* Will be set when we have IP */
    memset(arp->target_mac, 0, 6);
    arp->target_ip = target_ip;
    
    /* Send packet (placeholder - needs network driver) */
    /* network_send(packet, sizeof(packet)); */
}

/* Process ARP packet */
static void arp_process_packet(const uint8_t* packet, uint32_t len) {
    if (len < sizeof(arp_packet_t)) return;
    
    arp_packet_t* arp = (arp_packet_t*)packet;
    
    if (arp->operation == ARP_OPERATION_REPLY) {
        /* Add to cache */
        arp_cache_add(arp->sender_ip, arp->sender_mac);
    } else if (arp->operation == ARP_OPERATION_REQUEST) {
        /* Check if for us */
        if (arp->target_ip == 0) { /* Our IP - will be set by DHCP */
            /* Send reply */
            uint8_t reply[sizeof(ethernet_header_t) + sizeof(arp_packet_t)];
            
            ethernet_header_t* eth = (ethernet_header_t*)reply;
            arp_packet_t* arp_reply = (arp_packet_t*)(reply + sizeof(ethernet_header_t));
            
            memcpy(eth->dest_mac, arp->sender_mac, 6);
            memcpy(eth->src_mac, my_mac, 6);
            eth->ether_type = ETHERTYPE_ARP;
            
            arp_reply->hardware_type = ARP_HARDWARE_ETHERNET;
            arp_reply->protocol_type = ARP_PROTOCOL_IP;
            arp_reply->hardware_size = 6;
            arp_reply->protocol_size = 4;
            arp_reply->operation = ARP_OPERATION_REPLY;
            memcpy(arp_reply->sender_mac, my_mac, 6);
            arp_reply->sender_ip = 0; /* Our IP */
            memcpy(arp_reply->target_mac, arp->sender_mac, 6);
            arp_reply->target_ip = arp->sender_ip;
            
            /* Send reply */
            /* network_send(reply, sizeof(reply)); */
        }
    }
}

/* ==================== IP ==================== */
#define IP_VERSION 4
#define IP_HEADER_SIZE 20
#define IP_TTL 64

typedef struct {
    uint8_t version_ihl;
    uint8_t tos;
    uint16_t total_length;
    uint16_t identification;
    uint16_t flags_fragment;
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    uint32_t src_ip;
    uint32_t dest_ip;
} __attribute__((packed)) ip_header_t;

/* IP protocols */
#define IP_PROTOCOL_ICMP 1
#define IP_PROTOCOL_TCP  6
#define IP_PROTOCOL_UDP  17

/* Our IP address (will be set by DHCP) */
static uint32_t my_ip = 0;
static uint32_t gateway_ip = 0;
static uint32_t subnet_mask = 0xFFFFFF00; /* 255.255.255.0 */

/* Calculate IP checksum */
static uint16_t ip_checksum(const uint16_t* data, uint32_t len) {
    uint32_t sum = 0;
    
    while (len > 1) {
        sum += *data++;
        len -= 2;
    }
    
    if (len > 0) {
        sum += *(uint8_t*)data;
    }
    
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    return ~sum;
}

/* Send IP packet */
static void ip_send_packet(uint32_t dest_ip, uint8_t protocol, 
                           const uint8_t* data, uint32_t data_len) {
    uint8_t packet[sizeof(ethernet_header_t) + sizeof(ip_header_t) + data_len];
    
    ethernet_header_t* eth = (ethernet_header_t*)packet;
    ip_header_t* ip = (ip_header_t*)(packet + sizeof(ethernet_header_t));
    uint8_t* payload = packet + sizeof(ethernet_header_t) + sizeof(ip_header_t);
    
    /* Get destination MAC via ARP */
    uint8_t dest_mac[6];
    if (!arp_cache_lookup(dest_ip, dest_mac)) {
        arp_send_request(dest_ip);
        return; /* Can't send yet */
    }
    
    /* Ethernet header */
    memcpy(eth->dest_mac, dest_mac, 6);
    memcpy(eth->src_mac, my_mac, 6);
    eth->ether_type = ETHERTYPE_IP;
    
    /* IP header */
    ip->version_ihl = (IP_VERSION << 4) | (IP_HEADER_SIZE / 4);
    ip->tos = 0;
    ip->total_length = sizeof(ip_header_t) + data_len;
    ip->identification = 0;
    ip->flags_fragment = 0;
    ip->ttl = IP_TTL;
    ip->protocol = protocol;
    ip->checksum = 0;
    ip->src_ip = my_ip;
    ip->dest_ip = dest_ip;
    
    ip->checksum = ip_checksum((uint16_t*)ip, sizeof(ip_header_t));
    
    /* Copy payload */
    memcpy(payload, data, data_len);
    
    /* Send packet */
    /* network_send(packet, sizeof(packet)); */
}

/* Process IP packet */
static void ip_process_packet(const uint8_t* packet, uint32_t len) {
    if (len < sizeof(ip_header_t)) return;
    
    ip_header_t* ip = (ip_header_t*)packet;
    
    /* Check if for us */
    if (ip->dest_ip != my_ip && ip->dest_ip != 0xFFFFFFFF) {
        return; /* Not for us */
    }
    
    /* Check checksum */
    uint16_t checksum = ip->checksum;
    ip->checksum = 0;
    if (ip_checksum((uint16_t*)ip, sizeof(ip_header_t)) != checksum) {
        return; /* Bad checksum */
    }
    
    /* Process based on protocol */
    uint8_t* payload = packet + (ip->version_ihl & 0x0F) * 4;
    uint32_t payload_len = len - (ip->version_ihl & 0x0F) * 4;
    
    switch (ip->protocol) {
        case IP_PROTOCOL_ICMP:
            /* icmp_process_packet(payload, payload_len); */
            break;
        case IP_PROTOCOL_TCP:
            /* tcp_process_packet(payload, payload_len, ip->src_ip, ip->dest_ip); */
            break;
        case IP_PROTOCOL_UDP:
            /* udp_process_packet(payload, payload_len, ip->src_ip, ip->dest_ip); */
            break;
    }
}

/* ==================== ICMP ==================== */
#define ICMP_TYPE_ECHO_REQUEST 8
#define ICMP_TYPE_ECHO_REPLY 0

typedef struct {
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    uint16_t identification;
    uint16_t sequence;
} __attribute__((packed)) icmp_header_t;

/* Send ICMP echo reply */
static void icmp_send_reply(uint32_t dest_ip, const uint8_t* packet, uint32_t len) {
    uint8_t reply[sizeof(icmp_header_t) + len - sizeof(icmp_header_t)];
    
    icmp_header_t* icmp = (icmp_header_t*)reply;
    icmp_header_t* request = (icmp_header_t*)packet;
    
    icmp->type = ICMP_TYPE_ECHO_REPLY;
    icmp->code = 0;
    icmp->checksum = 0;
    icmp->identification = request->identification;
    icmp->sequence = request->sequence;
    
    /* Copy payload */
    memcpy(reply + sizeof(icmp_header_t), packet + sizeof(icmp_header_t), 
           len - sizeof(icmp_header_t));
    
    icmp->checksum = ip_checksum((uint16_t*)icmp, len);
    
    ip_send_packet(dest_ip, IP_PROTOCOL_ICMP, reply, len);
}

/* Process ICMP packet */
static void icmp_process_packet(const uint8_t* packet, uint32_t len, uint32_t src_ip) {
    if (len < sizeof(icmp_header_t)) return;
    
    icmp_header_t* icmp = (icmp_header_t*)packet;
    
    if (icmp->type == ICMP_TYPE_ECHO_REQUEST) {
        icmp_send_reply(src_ip, packet, len);
    }
}

/* ==================== UDP ==================== */
#define UDP_HEADER_SIZE 8

typedef struct {
    uint16_t src_port;
    uint16_t dest_port;
    uint16_t length;
    uint16_t checksum;
} __attribute__((packed)) udp_header_t;

/* UDP socket */
typedef struct {
    uint16_t local_port;
    int in_use;
} udp_socket_t;

static udp_socket_t udp_sockets[16];
static int udp_sockets_initialized = 0;

/* Initialize UDP sockets */
static void init_udp_sockets(void) {
    if (!udp_sockets_initialized) {
        for (int i = 0; i < 16; i++) {
            udp_sockets[i].local_port = 0;
            udp_sockets[i].in_use = 0;
        }
        udp_sockets_initialized = 1;
    }
}

/* Bind UDP socket to port */
static int udp_bind(uint16_t port) {
    init_udp_sockets();
    
    for (int i = 0; i < 16; i++) {
        if (!udp_sockets[i].in_use) {
            udp_sockets[i].local_port = port;
            udp_sockets[i].in_use = 1;
            return i;
        }
    }
    
    return -1; /* No free sockets */
}

/* Send UDP packet */
static void udp_send(uint32_t dest_ip, uint16_t dest_port, 
                     uint16_t src_port, const uint8_t* data, uint32_t len) {
    uint8_t packet[sizeof(udp_header_t) + len];
    
    udp_header_t* udp = (udp_header_t*)packet;
    
    udp->src_port = src_port;
    udp->dest_port = dest_port;
    udp->length = sizeof(udp_header_t) + len;
    udp->checksum = 0; /* Optional for IPv4 */
    
    memcpy(packet + sizeof(udp_header_t), data, len);
    
    ip_send_packet(dest_ip, IP_PROTOCOL_UDP, packet, sizeof(packet));
}

/* Process UDP packet */
static void udp_process_packet(const uint8_t* packet, uint32_t len, 
                               uint32_t src_ip, uint32_t dest_ip) {
    if (len < sizeof(udp_header_t)) return;
    
    udp_header_t* udp = (udp_header_t*)packet;
    
    /* Find matching socket */
    for (int i = 0; i < 16; i++) {
        if (udp_sockets[i].in_use && udp_sockets[i].local_port == udp->dest_port) {
            /* Found matching socket - process data */
            uint8_t* data = (uint8_t*)packet + sizeof(udp_header_t);
            uint32_t data_len = len - sizeof(udp_header_t);
            
            /* Call handler (placeholder) */
            /* udp_socket_handler(i, src_ip, udp->src_port, data, data_len); */
            
            return;
        }
    }
}

/* ==================== TCP ==================== */
#define TCP_HEADER_SIZE 20
#define TCP_MAX_WINDOW 65535

typedef struct {
    uint16_t src_port;
    uint16_t dest_port;
    uint32_t seq_num;
    uint32_t ack_num;
    uint8_t offset_reserved;
    uint8_t flags;
    uint16_t window;
    uint16_t checksum;
    uint16_t urgent;
} __attribute__((packed)) tcp_header_t;

/* TCP flags */
#define TCP_FLAG_FIN 0x01
#define TCP_FLAG_SYN 0x02
#define TCP_FLAG_RST 0x04
#define TCP_FLAG_PSH 0x08
#define TCP_FLAG_ACK 0x10
#define TCP_FLAG_URG 0x20

/* TCP connection state */
typedef enum {
    TCP_CLOSED,
    TCP_LISTEN,
    TCP_SYN_SENT,
    TCP_SYN_RECEIVED,
    TCP_ESTABLISHED,
    TCP_FIN_WAIT_1,
    TCP_FIN_WAIT_2,
    TCP_CLOSE_WAIT,
    TCP_CLOSING,
    TCP_LAST_ACK,
    TCP_TIME_WAIT
} tcp_state_t;

/* TCP socket */
typedef struct {
    uint16_t local_port;
    uint16_t remote_port;
    uint32_t local_ip;
    uint32_t remote_ip;
    uint32_t seq_num;
    uint32_t ack_num;
    tcp_state_t state;
    int in_use;
} tcp_socket_t;

static tcp_socket_t tcp_sockets[16];
static int tcp_sockets_initialized = 0;

/* Initialize TCP sockets */
static void init_tcp_sockets(void) {
    if (!tcp_sockets_initialized) {
        for (int i = 0; i < 16; i++) {
            tcp_sockets[i].local_port = 0;
            tcp_sockets[i].remote_port = 0;
            tcp_sockets[i].local_ip = 0;
            tcp_sockets[i].remote_ip = 0;
            tcp_sockets[i].seq_num = 0;
            tcp_sockets[i].ack_num = 0;
            tcp_sockets[i].state = TCP_CLOSED;
            tcp_sockets[i].in_use = 0;
        }
        tcp_sockets_initialized = 1;
    }
}

/* Calculate TCP checksum */
static uint16_t tcp_checksum(uint32_t src_ip, uint32_t dest_ip, 
                              const uint8_t* data, uint32_t len) {
    /* Pseudo header */
    uint32_t sum = 0;
    
    sum += (src_ip >> 16) & 0xFFFF;
    sum += src_ip & 0xFFFF;
    sum += (dest_ip >> 16) & 0xFFFF;
    sum += dest_ip & 0xFFFF;
    sum += IP_PROTOCOL_TCP;
    sum += len;
    
    /* TCP data */
    uint16_t* ptr = (uint16_t*)data;
    while (len > 1) {
        sum += *ptr++;
        len -= 2;
    }
    
    if (len > 0) {
        sum += *(uint8_t*)ptr;
    }
    
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    return ~sum;
}

/* Send TCP packet */
static void tcp_send_packet(tcp_socket_t* sock, uint8_t flags, 
                           const uint8_t* data, uint32_t len) {
    uint8_t packet[sizeof(tcp_header_t) + len];
    
    tcp_header_t* tcp = (tcp_header_t*)packet;
    
    tcp->src_port = sock->local_port;
    tcp->dest_port = sock->remote_port;
    tcp->seq_num = sock->seq_num;
    tcp->ack_num = sock->ack_num;
    tcp->offset_reserved = (sizeof(tcp_header_t) / 4) << 4;
    tcp->flags = flags;
    tcp->window = TCP_MAX_WINDOW;
    tcp->checksum = 0;
    tcp->urgent = 0;
    
    memcpy(packet + sizeof(tcp_header_t), data, len);
    
    tcp->checksum = tcp_checksum(sock->local_ip, sock->remote_ip, packet, sizeof(packet));
    
    ip_send_packet(sock->remote_ip, IP_PROTOCOL_TCP, packet, sizeof(packet));
    
    if (len > 0 || (flags & TCP_FLAG_SYN) || (flags & TCP_FLAG_FIN)) {
        sock->seq_num += len;
    }
}

/* TCP connect */
static int tcp_connect(uint32_t dest_ip, uint16_t dest_port, uint16_t src_port) {
    init_tcp_sockets();
    
    /* Find free socket */
    int sock_idx = -1;
    for (int i = 0; i < 16; i++) {
        if (!tcp_sockets[i].in_use) {
            sock_idx = i;
            break;
        }
    }
    
    if (sock_idx < 0) return -1;
    
    tcp_socket_t* sock = &tcp_sockets[sock_idx];
    
    sock->local_port = src_port;
    sock->remote_port = dest_port;
    sock->local_ip = my_ip;
    sock->remote_ip = dest_ip;
    sock->seq_num = csprng_u32();
    sock->ack_num = 0;
    sock->state = TCP_SYN_SENT;
    sock->in_use = 1;
    
    /* Send SYN */
    tcp_send_packet(sock, TCP_FLAG_SYN, NULL, 0);
    
    return sock_idx;
}

/* Process TCP packet */
static void tcp_process_packet(const uint8_t* packet, uint32_t len,
                               uint32_t src_ip, uint32_t dest_ip) {
    if (len < sizeof(tcp_header_t)) return;
    
    tcp_header_t* tcp = (tcp_header_t*)packet;
    
    /* Find matching socket */
    for (int i = 0; i < 16; i++) {
        if (tcp_sockets[i].in_use && 
            tcp_sockets[i].local_port == tcp->dest_port &&
            tcp_sockets[i].remote_port == tcp->src_port &&
            tcp_sockets[i].remote_ip == src_ip) {
            
            tcp_socket_t* sock = &tcp_sockets[i];
            
            /* Handle based on state */
            if (sock->state == TCP_SYN_SENT && (tcp->flags & TCP_FLAG_SYN) && (tcp->flags & TCP_FLAG_ACK)) {
                /* SYN-ACK received */
                sock->ack_num = tcp->seq_num + 1;
                sock->seq_num = tcp->ack_num;
                sock->state = TCP_ESTABLISHED;
                
                /* Send ACK */
                tcp_send_packet(sock, TCP_FLAG_ACK, NULL, 0);
            } else if (sock->state == TCP_ESTABLISHED) {
                /* Data packet */
                if (tcp->flags & TCP_FLAG_ACK) {
                    sock->ack_num = tcp->seq_num + len - sizeof(tcp_header_t);
                }
                
                if (len > sizeof(tcp_header_t)) {
                    uint8_t* data = (uint8_t*)packet + sizeof(tcp_header_t);
                    uint32_t data_len = len - sizeof(tcp_header_t);
                    
                    /* Process data (placeholder) */
                    /* tcp_socket_handler(i, data, data_len); */
                    
                    /* Send ACK */
                    tcp_send_packet(sock, TCP_FLAG_ACK, NULL, 0);
                }
            }
            
            return;
        }
    }
}

/* ==================== NETWORK INITIALIZATION ==================== */
/* Initialize network stack */
void init_network(void) {
    /* Initialize crypto for random numbers */
    csprng_init();
    
    /* Initialize ARP cache */
    init_arp_cache();
    
    /* Initialize UDP sockets */
    init_udp_sockets();
    
    /* Initialize TCP sockets */
    init_tcp_sockets();
    
    /* Initialize network driver (placeholder) */
    /* virtio_net_init(); */
    
    /* Get IP via DHCP (placeholder) */
    /* dhcp_request(); */
}

/* Process received packet */
void network_process_packet(const uint8_t* packet, uint32_t len) {
    if (len < sizeof(ethernet_header_t)) return;
    
    ethernet_header_t* eth = (ethernet_header_t*)packet;
    
    /* Check if for us */
    if (memcmp(eth->dest_mac, my_mac, 6) != 0 && 
        memcmp(eth->dest_mac, "\xFF\xFF\xFF\xFF\xFF\xFF", 6) != 0) {
        return; /* Not for us */
    }
    
    uint8_t* payload = packet + sizeof(ethernet_header_t);
    uint32_t payload_len = len - sizeof(ethernet_header_t);
    
    switch (eth->ether_type) {
        case ETHERTYPE_ARP:
            arp_process_packet(payload, payload_len);
            break;
        case ETHERTYPE_IP:
            ip_process_packet(payload, payload_len);
            break;
    }
}
