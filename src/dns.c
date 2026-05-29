/* BenOS - DNS Resolver
 * Implements DNS client for hostname resolution
 */

#include "benos.h"

/* ==================== DNS PROTOCOL ==================== */
#define DNS_PORT 53
#define DNS_MAX_PACKET_SIZE 512

typedef struct {
    uint16_t id;
    uint16_t flags;
    uint16_t questions;
    uint16_t answers;
    uint16_t authority;
    uint16_t additional;
} __attribute__((packed)) dns_header_t;

/* DNS flags */
#define DNS_FLAG_RECURSION_DESIRED 0x0100

/* DNS question types */
#define DNS_TYPE_A 1

/* DNS question classes */
#define DNS_CLASS_IN 1

/* DNS response codes */
#define DNS_RESPONSE_NO_ERROR 0

/* Encode DNS name (labels with length prefix) */
static int dns_encode_name(const char* hostname, uint8_t* buffer) {
    int offset = 0;
    int label_start = 0;
    
    for (int i = 0; ; i++) {
        if (hostname[i] == '.' || hostname[i] == 0) {
            int label_len = i - label_start;
            buffer[offset++] = label_len;
            
            for (int j = label_start; j < i; j++) {
                buffer[offset++] = hostname[j];
            }
            
            label_start = i + 1;
            
            if (hostname[i] == 0) {
                buffer[offset++] = 0; /* Root label */
                break;
            }
        }
    }
    
    return offset;
}

/* Decode DNS name (labels with length prefix) */
static int dns_decode_name(const uint8_t* packet, int offset, char* name) {
    int name_offset = 0;
    
    while (1) {
        uint8_t len = packet[offset];
        
        if (len == 0) {
            name[name_offset] = 0;
            return offset + 1;
        }
        
        /* Check for compression pointer */
        if ((len & 0xC0) == 0xC0) {
            uint16_t pointer = ((len & 0x3F) << 8) | packet[offset + 1];
            /* Recursively decode (simplified - just skip for now) */
            return offset + 2;
        }
        
        /* Copy label */
        if (name_offset > 0) {
            name[name_offset++] = '.';
        }
        
        offset++;
        for (int i = 0; i < len; i++) {
            name[name_offset++] = packet[offset++];
        }
    }
}

/* Send DNS query */
static void dns_send_query(const char* hostname, uint16_t query_id) {
    uint8_t packet[DNS_MAX_PACKET_SIZE];
    
    dns_header_t* header = (dns_header_t*)packet;
    
    header->id = query_id;
    header->flags = DNS_FLAG_RECURSION_DESIRED;
    header->questions = 1;
    header->answers = 0;
    header->authority = 0;
    header->additional = 0;
    
    /* Encode hostname */
    int name_offset = sizeof(dns_header_t);
    name_offset += dns_encode_name(hostname, packet + name_offset);
    
    /* Add question type and class */
    uint16_t* type = (uint16_t*)(packet + name_offset);
    *type = DNS_TYPE_A;
    name_offset += 2;
    
    uint16_t* class = (uint16_t*)(packet + name_offset);
    *class = DNS_CLASS_IN;
    name_offset += 2;
    
    /* Send via UDP to DNS server */
    /* Use Google DNS (8.8.8.8) or gateway DNS */
    uint32_t dns_server = 0x08080808; /* 8.8.8.8 */
    udp_send(dns_server, DNS_PORT, csprng_range(1024, 65535), 
             packet, name_offset);
}

/* Parse DNS response */
static uint32_t dns_parse_response(const uint8_t* packet, uint32_t len) {
    if (len < sizeof(dns_header_t)) return 0;
    
    dns_header_t* header = (dns_header_t*)packet;
    
    /* Check response code */
    uint16_t response_code = header->flags & 0x000F;
    if (response_code != DNS_RESPONSE_NO_ERROR) {
        return 0;
    }
    
    /* Skip questions */
    int offset = sizeof(dns_header_t);
    
    /* Skip question section */
    for (int i = 0; i < header->questions; i++) {
        while (packet[offset] != 0) {
            uint8_t len = packet[offset];
            offset += len + 1;
        }
        offset++; /* Skip null */
        offset += 4; /* Skip type and class */
    }
    
    /* Parse answers */
    for (int i = 0; i < header->answers; i++) {
        /* Skip name (may be compressed) */
        if ((packet[offset] & 0xC0) == 0xC0) {
            offset += 2;
        } else {
            while (packet[offset] != 0) {
                uint8_t len = packet[offset];
                offset += len + 1;
            }
            offset++;
        }
        
        uint16_t type = *(uint16_t*)(packet + offset);
        offset += 2;
        
        uint16_t class = *(uint16_t*)(packet + offset);
        offset += 2;
        
        uint32_t ttl = *(uint32_t*)(packet + offset);
        offset += 4;
        
        uint16_t data_len = *(uint16_t*)(packet + offset);
        offset += 2;
        
        /* Check if A record */
        if (type == DNS_TYPE_A && data_len == 4) {
            uint32_t ip = *(uint32_t*)(packet + offset);
            return ip;
        }
        
        offset += data_len;
    }
    
    return 0;
}

/* DNS cache */
#define DNS_CACHE_SIZE 32

typedef struct {
    char hostname[256];
    uint32_t ip;
    uint64_t timeout;
} dns_cache_entry_t;

static dns_cache_entry_t dns_cache[DNS_CACHE_SIZE];
static int dns_cache_initialized = 0;

/* Initialize DNS cache */
static void init_dns_cache(void) {
    if (!dns_cache_initialized) {
        for (int i = 0; i < DNS_CACHE_SIZE; i++) {
            dns_cache[i].hostname[0] = 0;
            dns_cache[i].ip = 0;
            dns_cache[i].timeout = 0;
        }
        dns_cache_initialized = 1;
    }
}

/* Add to DNS cache */
static void dns_cache_add(const char* hostname, uint32_t ip) {
    init_dns_cache();
    
    /* Find free entry or oldest */
    int oldest = 0;
    uint64_t oldest_time = dns_cache[0].timeout;
    
    for (int i = 0; i < DNS_CACHE_SIZE; i++) {
        if (dns_cache[i].hostname[0] == 0) {
            oldest = i;
            break;
        }
        if (dns_cache[i].timeout < oldest_time) {
            oldest = i;
            oldest_time = dns_cache[i].timeout;
        }
    }
    
    strncpy(dns_cache[oldest].hostname, hostname, 255);
    dns_cache[oldest].hostname[255] = 0;
    dns_cache[oldest].ip = ip;
    dns_cache[oldest].timeout = rdtsc() + 30000000000ULL; /* 30 seconds */
}

/* Lookup in DNS cache */
static uint32_t dns_cache_lookup(const char* hostname) {
    init_dns_cache();
    
    uint64_t now = rdtsc();
    
    for (int i = 0; i < DNS_CACHE_SIZE; i++) {
        if (strcmp(dns_cache[i].hostname, hostname) == 0 && 
            dns_cache[i].timeout > now) {
            return dns_cache[i].ip;
        }
    }
    
    return 0;
}

/* Resolve hostname */
uint32_t dns_resolve(const char* hostname) {
    /* Check cache first */
    uint32_t cached_ip = dns_cache_lookup(hostname);
    if (cached_ip != 0) {
        return cached_ip;
    }
    
    /* Send DNS query */
    uint16_t query_id = csprng_u16();
    dns_send_query(hostname, query_id);
    
    /* Wait for response (in real implementation, this would be async) */
    /* For now, return 0 as placeholder */
    return 0;
}
