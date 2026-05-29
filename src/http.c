/* BenOS - HTTP Client
 * Implements basic HTTP/1.1 client for web requests
 */

#include "benos.h"

/* ==================== HTTP PROTOCOL ==================== */
#define HTTP_PORT 80
#define HTTP_MAX_RESPONSE_SIZE 4096
#define HTTP_MAX_HEADER_SIZE 1024

/* HTTP response parser */
typedef struct {
    int status_code;
    char status_message[64];
    char headers[HTTP_MAX_HEADER_SIZE];
    char body[HTTP_MAX_RESPONSE_SIZE];
    uint32_t body_length;
} http_response_t;

/* Send HTTP GET request */
static void http_send_request(uint32_t server_ip, const char* host, const char* path) {
    char request[512];
    int offset = 0;
    
    /* Request line */
    offset += sprintf(request + offset, "GET %s HTTP/1.1\r\n", path);
    
    /* Headers */
    offset += sprintf(request + offset, "Host: %s\r\n", host);
    offset += sprintf(request + offset, "User-Agent: BenOS/1.0\r\n");
    offset += sprintf(request + offset, "Accept: */*\r\n");
    offset += sprintf(request + offset, "Connection: close\r\n");
    offset += sprintf(request + offset, "\r\n");
    
    /* Connect to server */
    int sock = tcp_connect(server_ip, HTTP_PORT, csprng_range(1024, 65535));
    
    if (sock >= 0) {
        /* Send request */
        /* tcp_send(sock, request, offset); */
    }
}

/* Parse HTTP response */
static int http_parse_response(const char* data, uint32_t len, http_response_t* response) {
    if (len < 12) return -1; /* Minimum HTTP response */
    
    /* Parse status line */
    if (strncmp(data, "HTTP/1.", 7) != 0) return -1;
    
    const char* status_start = data + 9;
    response->status_code = atoi(status_start);
    
    /* Find status message */
    const char* status_msg_start = status_start;
    while (*status_msg_start && *status_msg_start != ' ') status_msg_start++;
    if (*status_msg_start) status_msg_start++;
    
    const char* status_msg_end = status_msg_start;
    while (*status_msg_end && *status_msg_end != '\r') status_msg_end++;
    
    int msg_len = status_msg_end - status_msg_start;
    if (msg_len > 63) msg_len = 63;
    memcpy(response->status_message, status_msg_start, msg_len);
    response->status_message[msg_len] = 0;
    
    /* Find end of headers */
    const char* headers_end = strstr(data, "\r\n\r\n");
    if (!headers_end) return -1;
    
    /* Copy headers */
    int headers_len = headers_end - data;
    if (headers_len > HTTP_MAX_HEADER_SIZE - 1) headers_len = HTTP_MAX_HEADER_SIZE - 1;
    memcpy(response->headers, data, headers_len);
    response->headers[headers_len] = 0;
    
    /* Copy body */
    const char* body_start = headers_end + 4;
    int body_len = len - (body_start - data);
    if (body_len > HTTP_MAX_RESPONSE_SIZE - 1) body_len = HTTP_MAX_RESPONSE_SIZE - 1;
    memcpy(response->body, body_start, body_len);
    response->body[body_len] = 0;
    response->body_length = body_len;
    
    return 0;
}

/* Get HTTP header value */
static const char* http_get_header(const http_response_t* response, const char* header_name) {
    static char value[256];
    
    char search[128];
    sprintf(search, "%s:", header_name);
    
    const char* found = strstr(response->headers, search);
    if (!found) return NULL;
    
    found += strlen(search);
    while (*found == ' ') found++;
    
    const char* end = found;
    while (*end && *end != '\r') end++;
    
    int len = end - found;
    if (len > 255) len = 255;
    memcpy(value, found, len);
    value[len] = 0;
    
    return value;
}

/* HTTP GET request (main entry point) */
int http_get(const char* host, const char* path, char* response, uint32_t max_len) {
    /* Resolve hostname */
    uint32_t server_ip = dns_resolve(host);
    if (server_ip == 0) {
        return -1; /* DNS resolution failed */
    }
    
    /* Send request */
    http_send_request(server_ip, host, path);
    
    /* Wait for response (in real implementation, this would be async) */
    /* For now, return 0 as placeholder */
    return 0;
}

/* HTTPS GET request (placeholder - would need TLS) */
int https_get(const char* host, const char* path, char* response, uint32_t max_len) {
    /* HTTPS requires TLS implementation */
    /* For now, return error */
    return -1;
}
