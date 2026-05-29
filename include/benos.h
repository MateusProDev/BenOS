#ifndef BENOS_H
#define BENOS_H

#include <stdint.h>
#include <stddef.h>

/* ==================== STIVALE2 STRUCTURES ==================== */
/* Stivale2 header structure for Limine bootloader */
struct stivale2_header {
    uint64_t entry_point;
    uint64_t stack;
    uint64_t flags;
    uint64_t tags[];
} __attribute__((packed));

/* Stivale2 framebuffer tag */
struct stivale2_header_framebuffer {
    uint64_t tag;
    uint64_t next;
    uint64_t framebuffer_width;
    uint64_t framebuffer_height;
    uint64_t framebuffer_bpp;
} __attribute__((packed));

/* Stivale2 framebuffer information */
struct stivale2_struct_tag_framebuffer {
    uint64_t tag;
    uint64_t next;
    uint64_t framebuffer_addr;
    uint64_t framebuffer_width;
    uint64_t framebuffer_height;
    uint64_t framebuffer_pitch;
    uint16_t framebuffer_bpp;
    uint16_t framebuffer_type;
    uint8_t  red_mask_size;
    uint8_t  red_mask_shift;
    uint8_t  green_mask_size;
    uint8_t  green_mask_shift;
    uint8_t  blue_mask_size;
    uint8_t  blue_mask_shift;
    uint8_t  reserved[];
} __attribute__((packed));

/* Stivale2 module tag */
struct stivale2_struct_tag_module {
    uint64_t tag;
    uint64_t next;
    uint64_t module_count;
    uint64_t modules[];
} __attribute__((packed));

/* Stivale2 module structure */
struct stivale2_module {
    uint64_t begin;
    uint64_t end;
    uint64_t string;
    uint64_t reserved;
} __attribute__((packed));

/* Stivale2 main structure */
struct stivale2_struct {
    uint64_t bootloader_brand;
    uint64_t bootloader_version;
    uint64_t tags; /* Pointer to first tag */
} __attribute__((packed));

/* ==================== PORT I/O FUNCTIONS ==================== */
/* Inline assembly for port I/O */
static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outl(uint16_t port, uint32_t value) {
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint32_t inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* ==================== CPU FUNCTIONS ==================== */
/* Write-back and invalidate cache */
static inline void wbinvd(void) {
    __asm__ volatile ("wbinvd");
}

/* Read time-stamp counter */
static inline uint64_t rdtsc(void) {
    uint32_t low, high;
    __asm__ volatile ("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | low;
}

/* Halt CPU */
static inline void hlt(void) {
    __asm__ volatile ("hlt");
}

/* ==================== MEMORY FUNCTIONS ==================== */
/* Memory operations */
static inline void* memset(void* ptr, int value, size_t num) {
    uint8_t* p = (uint8_t*)ptr;
    while (num--) *p++ = (uint8_t)value;
    return ptr;
}

static inline void* memcpy(void* dest, const void* src, size_t num) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    while (num--) *d++ = *s++;
    return dest;
}

static inline int memcmp(const void* ptr1, const void* ptr2, size_t num) {
    const uint8_t* p1 = (const uint8_t*)ptr1;
    const uint8_t* p2 = (const uint8_t*)ptr2;
    while (num--) {
        if (*p1 != *p2) return *p1 - *p2;
        p1++;
        p2++;
    }
    return 0;
}

static inline size_t strlen(const char* str) {
    size_t len = 0;
    while (str[len]) len++;
    return len;
}

/* ==================== GRAPHICS STRUCTURES ==================== */
/* Color structure (RGBA) */
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} rgba_color_t;

/* Framebuffer information */
typedef struct {
    uint8_t* address;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint16_t bpp;
} framebuffer_t;

/* GUI button structure */
typedef struct {
    int x;
    int y;
    int width;
    int height;
    uint32_t color_normal;
    uint32_t color_hover;
    const char* text;
    int selected;
} button_t;

/* GUI text input structure */
typedef struct {
    int x;
    int y;
    int width;
    int height;
    char buffer[256];
    int cursor_pos;
    int active;
} text_input_t;

/* ==================== GFS FILE SYSTEM STRUCTURES ==================== */
/* GFS file entry (16 files max) */
#define GFS_MAX_FILES 16
#define GFS_FILENAME_LEN 16
#define GFS_SECTOR_SIZE 512

typedef struct {
    char filename[GFS_FILENAME_LEN];
    uint32_t start_sector;
    uint32_t size;
    uint8_t used;
} gfs_file_entry_t;

/* GFS superblock (sector 1) */
typedef struct {
    gfs_file_entry_t files[GFS_MAX_FILES];
    uint8_t reserved[448];
} gfs_superblock_t;

/* ==================== KEYBOARD STRUCTURES ==================== */
/* Keyboard scancode to ASCII mapping (US QWERTY) */
extern const char scancode_to_ascii[128];

/* Keyboard state */
typedef struct {
    uint8_t buffer[256];
    int head;
    int tail;
    int shift_pressed;
    int caps_lock;
} keyboard_state_t;

/* ==================== MOUSE STRUCTURES ==================== */
/* Mouse state */
typedef struct {
    int x;
    int y;
    int left_button;
    int right_button;
    int middle_button;
} mouse_state_t;

/* Mouse functions */
void init_mouse(void);
void mouse_update(void);
void draw_mouse_cursor(void);
int mouse_in_button(int bx, int by, int bw, int bh);
mouse_state_t* mouse_get_state(void);

/* ==================== ZERO TRACE FUNCTIONS ==================== */
/* Anti-forensics functions */
void purge_ram(void);
void clear_caches(void);
void secure_erase_disk(void);
void traffic_morphing(void);
void execute_zero_trace(void);

/* ==================== ANONYMITY FUNCTIONS ==================== */
/* Advanced anonymity layer */
void init_anonymity_layer(void);
void advanced_traffic_morphing(void);
void secure_send_packet(uint8_t* packet, uint32_t size);
void secure_receive_packet(uint8_t* packet, uint32_t size);
void apply_anti_fingerprinting(void);
void apply_kernel_hardening(void);
void randomize_mac_address(void);
void get_mac_address(uint8_t* mac);

/* ==================== CRYPTOGRAPHIC FUNCTIONS ==================== */
/* ChaCha20 stream cipher */
void chacha20_crypt(const uint8_t key[32], const uint8_t nonce[12], 
                    uint32_t counter, uint8_t* data, uint32_t len);

/* Poly1305 MAC */
void poly1305_mac(const uint8_t key[32], const uint8_t* message, uint32_t len, uint8_t tag[16]);

/* ChaCha20-Poly1305 AEAD */
void chacha20_poly1305_encrypt(const uint8_t key[32], const uint8_t nonce[12],
                               const uint8_t* plaintext, uint32_t plaintext_len,
                               const uint8_t* aad, uint32_t aad_len,
                               uint8_t* ciphertext, uint8_t tag[16]);
int chacha20_poly1305_decrypt(const uint8_t key[32], const uint8_t nonce[12],
                              const uint8_t* ciphertext, uint32_t ciphertext_len,
                              const uint8_t* aad, uint32_t aad_len,
                              const uint8_t tag[16], uint8_t* plaintext);

/* CSPRNG */
void csprng_init(void);
void csprng_bytes(uint8_t* buffer, uint32_t len);
uint32_t csprng_u32(void);
uint64_t csprng_u64(void);
uint32_t csprng_range(uint32_t min, uint32_t max);

/* SHA-256 */
void sha256_hash(const uint8_t* message, uint32_t len, uint8_t digest[32]);

/* HKDF key derivation */
void hkdf_sha256(const uint8_t* ikm, uint32_t ikm_len,
                const uint8_t* salt, uint32_t salt_len,
                const uint8_t* info, uint32_t info_len,
                uint8_t* okm, uint32_t okm_len);

/* ==================== NETWORK FUNCTIONS ==================== */
/* Network stack initialization */
void init_network(void);

/* Process received packet */
void network_process_packet(const uint8_t* packet, uint32_t len);

/* UDP functions */
int udp_bind(uint16_t port);
void udp_send(uint32_t dest_ip, uint16_t dest_port, uint16_t src_port, 
              const uint8_t* data, uint32_t len);

/* TCP functions */
int tcp_connect(uint32_t dest_ip, uint16_t dest_port, uint16_t src_port);

/* IP configuration */
extern uint32_t my_ip;
extern uint32_t gateway_ip;
extern uint32_t subnet_mask;

/* ==================== DHCP FUNCTIONS ==================== */
void dhcp_request(void);
uint32_t dhcp_get_ip(void);

/* ==================== DNS FUNCTIONS ==================== */
uint32_t dns_resolve(const char* hostname);

/* ==================== HTTP FUNCTIONS ==================== */
int http_get(const char* host, const char* path, char* response, uint32_t max_len);

/* ==================== SOCKS5 FUNCTIONS ==================== */
int socks5_connect(uint32_t proxy_ip, uint16_t proxy_port, 
                   uint32_t dest_ip, uint16_t dest_port);
int socks5_connect_hostname(uint32_t proxy_ip, uint16_t proxy_port,
                           const char* hostname, uint16_t dest_port);
int socks5_send(int sock, const uint8_t* data, uint32_t len);
int socks5_recv(int sock, uint8_t* data, uint32_t max_len);
void socks5_close(int sock);
int tor_connect(uint32_t tor_ip, uint32_t dest_ip, uint16_t dest_port);
int tor_connect_hostname(uint32_t tor_ip, const char* hostname, uint16_t dest_port);
int tor_http_get(uint32_t tor_ip, const char* host, const char* path, 
                 char* response, uint32_t max_len);

/* ==================== VIRTIO DRIVER FUNCTIONS ==================== */
int virtio_net_init(void);
int virtio_net_send(const uint8_t* data, uint32_t len);
int virtio_net_recv(uint8_t* data, uint32_t max_len);
void virtio_net_get_mac(uint8_t mac[6]);
int virtio_net_is_initialized(void);

/* ==================== MEMORY ALLOCATION ==================== */
void heap_init(void);
void* malloc(uint32_t size);
void free(void* ptr);
void* calloc(uint32_t num, uint32_t size);
void* realloc(void* ptr, uint32_t new_size);
uint32_t heap_get_free(void);
uint32_t heap_get_used(void);

/* ==================== TERMINAL FUNCTIONS ==================== */
void terminal_init(void);
void terminal_input(char c);
void terminal_execute(const char* cmd);
void terminal_print(const char* text);
void terminal_printf(const char* format, ...);
void terminal_render(void);
void terminal_activate(void);
void terminal_deactivate(void);
int terminal_is_active(void);

/* ==================== NETWORK CONFIG FUNCTIONS ==================== */
void netconfig_init(void);
void netconfig_render(void);
void netconfig_input(char c);
void netconfig_activate(void);
void netconfig_deactivate(void);
int netconfig_is_active(void);
int netconfig_get_dhcp_enabled(void);
int netconfig_get_tor_enabled(void);
uint32_t netconfig_get_tor_proxy(void);
uint16_t netconfig_get_tor_port(void);

/* ==================== BROWSER FUNCTIONS ==================== */
void browser_init(void);
void browser_render(void);
void browser_input(char c);
void browser_activate(void);
void browser_deactivate(void);
int browser_is_active(void);

/* ==================== GRAPHICS FUNCTIONS ==================== */
/* Graphics initialization */
void init_graphics(struct stivale2_struct_tag_framebuffer* fb_tag);

/* Pixel operations */
void put_pixel(int x, int y, uint32_t color);
uint32_t get_pixel(int x, int y);

/* Shape drawing */
void draw_rect(int x, int y, int width, int height, uint32_t color);
void draw_rounded_rect(int x, int y, int width, int height, int radius, uint32_t color);
void draw_circle(int x, int y, int radius, uint32_t color);

/* Background and status bar */
void draw_random_background(void);
void draw_section_background(int section);
void draw_status_bar(void);

/* Text rendering */
void draw_char(int x, int y, char c, uint32_t color);
void draw_string(int x, int y, const char* str, uint32_t color);
int string_width(const char* str);

/* GUI elements */
void draw_button(button_t* btn);
void draw_text_input(text_input_t* input);
void draw_background_gradient(void);
void draw_main_window(void);

/* ==================== KEYBOARD FUNCTIONS ==================== */
/* Keyboard initialization and handling */
void init_keyboard(void);
char keyboard_read_scancode(void);
char keyboard_get_char(void);
void keyboard_handle_interrupt(void);

/* ==================== MOUSE FUNCTIONS ==================== */
/* Mouse initialization and handling */
void init_mouse(void);
void mouse_handle_interrupt(void);
void mouse_update(void);
void draw_mouse_cursor(void);

/* ==================== GFS FUNCTIONS ==================== */
/* GFS file system functions */
void gfs_init(void);
void gfs_set_disk_image(uint8_t* image, uint32_t size);
int gfs_list_files(void);
gfs_file_entry_t* gfs_get_file(int index);
int gfs_find_file(const char* filename);
int gfs_create_file(const char* filename, const char* data, uint32_t size);
int gfs_read_file(const char* filename, char* buffer, uint32_t max_size);
int gfs_delete_file(const char* filename);
int gfs_format_disk(void);

/* ==================== UTILITY FUNCTIONS ==================== */
/* String to integer conversion */
int atoi(const char* str);

/* Simple delay */
void delay(uint32_t milliseconds);

#endif /* BENOS_H */
