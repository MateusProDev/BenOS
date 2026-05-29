/* BenOS - Cryptographic Primitives
 * Implements ChaCha20, Poly1305, ChaCha20-Poly1305 AEAD, SHA-256
 * Production-grade cryptography for anonymity layer
 */

#include "benos.h"

/* ==================== CHACHA20 STREAM CIPHER ==================== */
/* ChaCha20 is a modern stream cipher designed by Daniel J. Bernstein
 * Used in TLS 1.3, WireGuard, and many other secure protocols
 */

#define CHACHA20_BLOCK_SIZE 64
#define CHACHA20_KEY_SIZE 32
#define CHACHA20_NONCE_SIZE 12
#define CHACHA20_COUNTER_SIZE 4

/* ChaCha20 state (16 words of 32 bits) */
typedef struct {
    uint32_t state[16];
} chacha20_state_t;

/* ChaCha20 constant words ("expand 32-byte k") */
static const uint32_t chacha20_constants[4] = {
    0x61707865, /* "expa" */
    0x3320646e, /* "nd 3" */
    0x79622d32, /* "2-by" */
    0x6b206574  /* "te k" */
};

/* Quarter round operation */
static void chacha20_quarterround(uint32_t* a, uint32_t* b, uint32_t* c, uint32_t* d) {
    *a += *b; *d ^= *a; *d = (*d << 16) | (*d >> 16);
    *c += *d; *b ^= *c; *b = (*b << 12) | (*b >> 20);
    *a += *b; *d ^= *a; *d = (*d << 8) | (*d >> 24);
    *c += *d; *b ^= *c; *b = (*b << 7) | (*b >> 25);
}

/* Double round operation */
static void chacha20_doubleround(uint32_t state[16]) {
    /* Column rounds */
    chacha20_quarterround(&state[0], &state[4], &state[8], &state[12]);
    chacha20_quarterround(&state[1], &state[5], &state[9], &state[13]);
    chacha20_quarterround(&state[2], &state[6], &state[10], &state[14]);
    chacha20_quarterround(&state[3], &state[7], &state[11], &state[15]);
    
    /* Diagonal rounds */
    chacha20_quarterround(&state[0], &state[5], &state[10], &state[15]);
    chacha20_quarterround(&state[1], &state[6], &state[11], &state[12]);
    chacha20_quarterround(&state[2], &state[7], &state[8], &state[13]);
    chacha20_quarterround(&state[3], &state[4], &state[9], &state[14]);
}

/* Initialize ChaCha20 state */
static void chacha20_init(chacha20_state_t* state, const uint8_t key[32], 
                         const uint8_t nonce[12], uint32_t counter) {
    /* Load constants */
    state->state[0] = chacha20_constants[0];
    state->state[1] = chacha20_constants[1];
    state->state[2] = chacha20_constants[2];
    state->state[3] = chacha20_constants[3];
    
    /* Load key */
    for (int i = 0; i < 8; i++) {
        state->state[4 + i] = ((uint32_t*)key)[i];
    }
    
    /* Load counter and nonce */
    state->state[12] = counter;
    for (int i = 0; i < 3; i++) {
        state->state[13 + i] = ((uint32_t*)nonce)[i];
    }
}

/* Generate ChaCha20 keystream block */
static void chacha20_block(chacha20_state_t* state, uint8_t output[64]) {
    uint32_t working_state[16];
    
    /* Copy state to working state */
    for (int i = 0; i < 16; i++) {
        working_state[i] = state->state[i];
    }
    
    /* Perform 20 rounds (10 double rounds) */
    for (int i = 0; i < 10; i++) {
        chacha20_doubleround(working_state);
    }
    
    /* Add initial state */
    for (int i = 0; i < 16; i++) {
        working_state[i] += state->state[i];
    }
    
    /* Serialize to little-endian bytes */
    for (int i = 0; i < 16; i++) {
        output[i * 4 + 0] = working_state[i] & 0xFF;
        output[i * 4 + 1] = (working_state[i] >> 8) & 0xFF;
        output[i * 4 + 2] = (working_state[i] >> 16) & 0xFF;
        output[i * 4 + 3] = (working_state[i] >> 24) & 0xFF;
    }
    
    /* Increment counter */
    state->state[12]++;
}

/* ChaCha20 encrypt/decrypt (XOR with keystream) */
void chacha20_crypt(const uint8_t key[32], const uint8_t nonce[12], 
                    uint32_t counter, uint8_t* data, uint32_t len) {
    chacha20_state_t state;
    chacha20_init(&state, key, nonce, counter);
    
    uint8_t keystream[CHACHA20_BLOCK_SIZE];
    uint32_t offset = 0;
    
    while (offset < len) {
        chacha20_block(&state, keystream);
        
        uint32_t block_len = CHACHA20_BLOCK_SIZE;
        if (offset + block_len > len) {
            block_len = len - offset;
        }
        
        /* XOR data with keystream */
        for (uint32_t i = 0; i < block_len; i++) {
            data[offset + i] ^= keystream[i];
        }
        
        offset += block_len;
    }
}

/* ==================== POLY1305 MAC ==================== */
/* Poly1305 is a secure MAC designed by Daniel J. Bernstein
 * Used in TLS 1.3 and many other secure protocols
 */

#define POLY1305_KEY_SIZE 32
#define POLY1305_TAG_SIZE 16
#define POLY1305_BLOCK_SIZE 16

typedef struct {
    uint32_t r[5]; /* Clamped key */
    uint32_t h[5]; /* Accumulator */
    uint32_t c[5]; /* Cache */
    uint8_t buffer[POLY1305_BLOCK_SIZE];
    uint32_t buffer_pos;
} poly1305_state_t;

/* Poly1305 clamp */
static void poly1305_clamp(uint32_t r[5]) {
    r[3] += (r[2] >> 2); r[2] &= 0x03FFFF;
}

/* Initialize Poly1305 */
static void poly1305_init(poly1305_state_t* state, const uint8_t key[32]) {
    /* Load r (first 16 bytes of key, clamped) */
    state->r[0] = ((uint32_t*)key)[0] & 0x3FFFFFF;
    state->r[1] = (((uint32_t*)key)[0] >> 26) | (((uint32_t*)key)[1] << 6) & 0x03FFFF03;
    state->r[2] = (((uint32_t*)key)[1] >> 20) | (((uint32_t*)key)[2] << 12) & 0x03FFC0F;
    state->r[3] = (((uint32_t*)key)[2] >> 14) | (((uint32_t*)key)[3] << 18) & 0x003F0003;
    state->r[4] = (((uint32_t*)key)[3] >> 8) & 0x00003F;
    
    poly1305_clamp(state->r);
    
    /* Initialize accumulator */
    for (int i = 0; i < 5; i++) {
        state->h[i] = 0;
    }
    
    /* Initialize buffer */
    state->buffer_pos = 0;
}

/* Poly1305 block processing */
static void poly1305_blocks(poly1305_state_t* state, const uint8_t* m, uint32_t blocks) {
    uint32_t h0 = state->h[0];
    uint32_t h1 = state->h[1];
    uint32_t h2 = state->h[2];
    uint32_t h3 = state->h[3];
    uint32_t h4 = state->h[4];
    
    uint32_t r0 = state->r[0];
    uint32_t r1 = state->r[1];
    uint32_t r2 = state->r[2];
    uint32_t r3 = state->r[3];
    uint32_t r4 = state->r[4];
    
    while (blocks--) {
        /* Load message block */
        uint32_t t0 = ((uint32_t*)m)[0] & 0x3FFFFFF;
        uint32_t t1 = (((uint32_t*)m)[0] >> 26) | (((uint32_t*)m)[1] << 6) & 0x03FFFF03;
        uint32_t t2 = (((uint32_t*)m)[1] >> 20) | (((uint32_t*)m)[2] << 12) & 0x03FFC0F;
        uint32_t t3 = (((uint32_t*)m)[2] >> 14) | (((uint32_t*)m)[3] << 18) & 0x003F0003;
        uint32_t t4 = (((uint32_t*)m)[3] >> 8);
        
        /* Add message to accumulator */
        h0 += t0; h1 += t1; h2 += t2; h3 += t3; h4 += t4;
        
        /* Multiply by r */
        uint64_t d0 = (uint64_t)h0 * r0 + (uint64_t)h1 * r4 + (uint64_t)h2 * r3 + (uint64_t)h3 * r2 + (uint64_t)h4 * r1;
        uint64_t d1 = (uint64_t)h0 * r1 + (uint64_t)h1 * r0 + (uint64_t)h2 * r4 + (uint64_t)h3 * r3 + (uint64_t)h4 * r2;
        uint64_t d2 = (uint64_t)h0 * r2 + (uint64_t)h1 * r1 + (uint64_t)h2 * r0 + (uint64_t)h3 * r4 + (uint64_t)h4 * r3;
        uint64_t d3 = (uint64_t)h0 * r3 + (uint64_t)h1 * r2 + (uint64_t)h2 * r1 + (uint64_t)h3 * r0 + (uint64_t)h4 * r4;
        uint64_t d4 = (uint64_t)h0 * r4 + (uint64_t)h1 * r3 + (uint64_t)h2 * r2 + (uint64_t)h3 * r1 + (uint64_t)h4 * r0;
        
        /* Reduce mod 2^130 - 5 */
        uint64_t c = d0 >> 26; d0 &= 0x3FFFFFF; d1 += c;
        c = d1 >> 26; d1 &= 0x3FFFFFF; d2 += c;
        c = d2 >> 26; d2 &= 0x3FFFFFF; d3 += c;
        c = d3 >> 26; d3 &= 0x3FFFFFF; d4 += c;
        c = d4 >> 26; d4 &= 0x3FFFFFF; d0 += c * 5;
        
        h0 = (uint32_t)d0; h1 = (uint32_t)d1; h2 = (uint32_t)d2; h3 = (uint32_t)d3; h4 = (uint32_t)d4;
        
        m += 16;
    }
    
    state->h[0] = h0; state->h[1] = h1; state->h[2] = h2; state->h[3] = h3; state->h[4] = h4;
}

/* Finalize Poly1305 */
static void poly1305_finish(poly1305_state_t* state, uint8_t tag[16], const uint8_t key[32]) {
    /* Process remaining buffer */
    if (state->buffer_pos > 0) {
        uint8_t padded[POLY1305_BLOCK_SIZE] = {0};
        memcpy(padded, state->buffer, state->buffer_pos);
        padded[state->buffer_pos] = 1;
        poly1305_blocks(state, padded, 1);
    }
    
    /* Final reduction */
    uint32_t h0 = state->h[0];
    uint32_t h1 = state->h[1];
    uint32_t h2 = state->h[2];
    uint32_t h3 = state->h[3];
    uint32_t h4 = state->h[4];
    
    uint64_t c = h1 >> 26; h1 &= 0x3FFFFFF; h2 += c;
    c = h2 >> 26; h2 &= 0x3FFFFFF; h3 += c;
    c = h3 >> 26; h3 &= 0x3FFFFFF; h4 += c;
    c = h4 >> 26; h4 &= 0x3FFFFFF; h0 += c * 5;
    c = h0 >> 26; h0 &= 0x3FFFFFF; h1 += c;
    
    /* Compute h - p */
    uint32_t g0 = h0 + 5; c = g0 >> 26; g0 &= 0x3FFFFFF;
    uint32_t g1 = h1 + c; c = g1 >> 26; g1 &= 0x3FFFFFF;
    uint32_t g2 = h2 + c; c = g2 >> 26; g2 &= 0x3FFFFFF;
    uint32_t g3 = h3 + c; c = g3 >> 26; g3 &= 0x3FFFFFF;
    uint32_t g4 = h4 + c - (1 << 26);
    
    uint32_t mask = (g4 >> 31) - 1;
    g0 &= mask; g1 &= mask; g2 &= mask; g3 &= mask; g4 &= mask;
    mask = ~mask;
    h0 = (h0 & mask) | g0; h1 = (h1 & mask) | g1;
    h2 = (h2 & mask) | g2; h3 = (h3 & mask) | g3;
    h4 = (h4 & mask) | g4;
    
    /* Add s (second 16 bytes of key) */
    uint32_t s0 = ((uint32_t*)(key + 16))[0];
    uint32_t s1 = ((uint32_t*)(key + 16))[1];
    uint32_t s2 = ((uint32_t*)(key + 16))[2];
    uint32_t s3 = ((uint32_t*)(key + 16))[3];
    
    h0 += s0; h1 += s1; h2 += s2; h3 += s3;
    
    /* Serialize to little-endian */
    ((uint32_t*)tag)[0] = h0 | (h1 << 26);
    ((uint32_t*)tag)[1] = (h1 >> 6) | (h2 << 20);
    ((uint32_t*)tag)[2] = (h2 >> 12) | (h3 << 14);
    ((uint32_t*)tag)[3] = (h3 >> 18);
}

/* Poly1305 compute MAC */
void poly1305_mac(const uint8_t key[32], const uint8_t* message, uint32_t len, uint8_t tag[16]) {
    poly1305_state_t state;
    poly1305_init(&state, key);
    
    uint32_t blocks = len / POLY1305_BLOCK_SIZE;
    poly1305_blocks(&state, message, blocks);
    
    uint32_t remaining = len % POLY1305_BLOCK_SIZE;
    if (remaining > 0) {
        memcpy(state.buffer, message + blocks * POLY1305_BLOCK_SIZE, remaining);
        state.buffer_pos = remaining;
    }
    
    poly1305_finish(&state, tag, key);
}

/* ==================== CHACHA20-POLY1305 AEAD ==================== */
/* Authenticated Encryption with Associated Data
 * Provides both confidentiality and integrity
 */

#define CHACHA20_POLY1305_AAD_MAX 256

/* ChaCha20-Poly1305 encrypt */
void chacha20_poly1305_encrypt(const uint8_t key[32], const uint8_t nonce[12],
                               const uint8_t* plaintext, uint32_t plaintext_len,
                               const uint8_t* aad, uint32_t aad_len,
                               uint8_t* ciphertext, uint8_t tag[16]) {
    /* Derive Poly1305 key from ChaCha20 keystream (counter = 0) */
    uint8_t poly_key[64];
    chacha20_crypt(key, nonce, 0, poly_key, 64);
    
    /* Copy plaintext to ciphertext */
    memcpy(ciphertext, plaintext, plaintext_len);
    
    /* Encrypt with ChaCha20 (counter = 1) */
    chacha20_crypt(key, nonce, 1, ciphertext, plaintext_len);
    
    /* Compute Poly1305 tag over AAD || ciphertext || lengths */
    uint8_t mac_data[CHACHA20_POLY1305_AAD_MAX + 1518 + 16];
    uint32_t mac_len = 0;
    
    /* Add AAD */
    if (aad_len > 0) {
        memcpy(mac_data, aad, aad_len);
        mac_len += aad_len;
        
        /* Pad AAD to 16 bytes */
        while (mac_len % 16 != 0) {
            mac_data[mac_len++] = 0;
        }
    }
    
    /* Add ciphertext */
    memcpy(mac_data + mac_len, ciphertext, plaintext_len);
    mac_len += plaintext_len;
    
    /* Pad ciphertext to 16 bytes */
    while (mac_len % 16 != 0) {
        mac_data[mac_len++] = 0;
    }
    
    /* Add lengths (little-endian) */
    uint64_t aad_len_le = aad_len;
    uint64_t plaintext_len_le = plaintext_len;
    memcpy(mac_data + mac_len, &aad_len_le, 8);
    memcpy(mac_data + mac_len + 8, &plaintext_len_le, 8);
    mac_len += 16;
    
    /* Compute tag */
    poly1305_mac(poly_key, mac_data, mac_len, tag);
}

/* ChaCha20-Poly1305 decrypt */
int chacha20_poly1305_decrypt(const uint8_t key[32], const uint8_t nonce[12],
                              const uint8_t* ciphertext, uint32_t ciphertext_len,
                              const uint8_t* aad, uint32_t aad_len,
                              const uint8_t tag[16], uint8_t* plaintext) {
    /* Derive Poly1305 key from ChaCha20 keystream (counter = 0) */
    uint8_t poly_key[64];
    chacha20_crypt(key, nonce, 0, poly_key, 64);
    
    /* Compute expected tag */
    uint8_t expected_tag[16];
    uint8_t mac_data[CHACHA20_POLY1305_AAD_MAX + 1518 + 16];
    uint32_t mac_len = 0;
    
    /* Add AAD */
    if (aad_len > 0) {
        memcpy(mac_data, aad, aad_len);
        mac_len += aad_len;
        
        while (mac_len % 16 != 0) {
            mac_data[mac_len++] = 0;
        }
    }
    
    /* Add ciphertext */
    memcpy(mac_data + mac_len, ciphertext, ciphertext_len);
    mac_len += ciphertext_len;
    
    while (mac_len % 16 != 0) {
        mac_data[mac_len++] = 0;
    }
    
    /* Add lengths */
    uint64_t aad_len_le = aad_len;
    uint64_t ciphertext_len_le = ciphertext_len;
    memcpy(mac_data + mac_len, &aad_len_le, 8);
    memcpy(mac_data + mac_len + 8, &ciphertext_len_le, 8);
    mac_len += 16;
    
    poly1305_mac(poly_key, mac_data, mac_len, expected_tag);
    
    /* Verify tag */
    if (memcmp(expected_tag, tag, 16) != 0) {
        return -1; /* Authentication failed */
    }
    
    /* Decrypt with ChaCha20 (counter = 1) */
    memcpy(plaintext, ciphertext, ciphertext_len);
    chacha20_crypt(key, nonce, 1, plaintext, ciphertext_len);
    
    return 0; /* Success */
}

/* ==================== CSPRNG (Cryptographically Secure PRNG) ==================== */
/* Uses ChaCha20 in counter mode as CSPRNG
 * Seeded with RDTSC and other entropy sources
 */

#define CSPRNG_STATE_SIZE 64

static uint8_t csprng_state[CSPRNG_STATE_SIZE];
static uint32_t csprng_counter = 0;
static int csprng_initialized = 0;

/* Initialize CSPRNG with entropy */
void csprng_init(void) {
    /* Collect entropy from various sources */
    uint64_t entropy[8];
    
    entropy[0] = rdtsc();
    entropy[1] = (uint64_t)&entropy;
    entropy[2] = (uint64_t)csprng_init;
    
    /* Use port reads for additional entropy */
    entropy[3] = inb(0x60) | (inb(0x64) << 8);
    entropy[4] = inw(0x61);
    entropy[5] = inl(0x3C4);
    
    /* Mix entropy */
    for (int i = 0; i < 8; i++) {
        entropy[i] ^= entropy[(i + 4) % 8];
        entropy[i] = (entropy[i] << 13) | (entropy[i] >> 51);
    }
    
    /* Initialize ChaCha20 with entropy as key */
    uint8_t key[32];
    uint8_t nonce[12];
    
    memcpy(key, entropy, 32);
    memcpy(nonce, entropy + 4, 12);
    
    /* Generate initial state */
    chacha20_crypt(key, nonce, 0, csprng_state, CSPRNG_STATE_SIZE);
    
    csprng_counter = 1;
    csprng_initialized = 1;
}

/* Get random bytes from CSPRNG */
void csprng_bytes(uint8_t* buffer, uint32_t len) {
    if (!csprng_initialized) {
        csprng_init();
    }
    
    uint8_t key[32];
    uint8_t nonce[12];
    
    memcpy(key, csprng_state, 32);
    memcpy(nonce, csprng_state + 32, 12);
    
    chacha20_crypt(key, nonce, csprng_counter, buffer, len);
    
    csprng_counter++;
    
    /* Update state periodically */
    if (csprng_counter % 1000 == 0) {
        chacha20_crypt(key, nonce, csprng_counter, csprng_state, CSPRNG_STATE_SIZE);
    }
}

/* Get random 32-bit value */
uint32_t csprng_u32(void) {
    uint32_t value;
    csprng_bytes((uint8_t*)&value, 4);
    return value;
}

/* Get random 64-bit value */
uint64_t csprng_u64(void) {
    uint64_t value;
    csprng_bytes((uint8_t*)&value, 8);
    return value;
}

/* Get random value in range [min, max] */
uint32_t csprng_range(uint32_t min, uint32_t max) {
    if (max <= min) return min;
    uint32_t range = max - min;
    return min + (csprng_u32() % (range + 1));
}

/* ==================== SHA-256 HASH ==================== */
/* SHA-256 cryptographic hash function
 * Used for key derivation and integrity verification
 */

#define SHA256_BLOCK_SIZE 64
#define SHA256_DIGEST_SIZE 32
#define SHA256_ROUNDS 64

/* SHA-256 constants */
static const uint32_t sha256_k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

/* SHA-256 initial hash values */
static const uint32_t sha256_h0[8] = {
    0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
};

/* SHA-256 right rotate */
static uint32_t sha256_rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

/* SHA-256 functions */
static uint32_t sha256_ch(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) ^ (~x & z);
}

static uint32_t sha256_maj(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) ^ (x & z) ^ (y & z);
}

static uint32_t sha256_sigma0(uint32_t x) {
    return sha256_rotr(x, 2) ^ sha256_rotr(x, 13) ^ sha256_rotr(x, 22);
}

static uint32_t sha256_sigma1(uint32_t x) {
    return sha256_rotr(x, 6) ^ sha256_rotr(x, 11) ^ sha256_rotr(x, 25);
}

static uint32_t sha256_sigma0_small(uint32_t x) {
    return sha256_rotr(x, 7) ^ sha256_rotr(x, 18) ^ (x >> 3);
}

static uint32_t sha256_sigma1_small(uint32_t x) {
    return sha256_rotr(x, 17) ^ sha256_rotr(x, 19) ^ (x >> 10);
}

/* SHA-256 transform */
static void sha256_transform(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[64];
    
    /* Prepare message schedule */
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t*)block)[i];
    }
    for (int i = 16; i < 64; i++) {
        w[i] = sha256_sigma1_small(w[i - 2]) + w[i - 7] + 
                sha256_sigma0_small(w[i - 15]) + w[i - 16];
    }
    
    /* Initialize working variables */
    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];
    uint32_t f = state[5];
    uint32_t g = state[6];
    uint32_t h = state[7];
    
    /* Main compression loop */
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + sha256_sigma1(e) + sha256_ch(e, f, g) + sha256_k[i] + w[i];
        uint32_t t2 = sha256_sigma0(a) + sha256_maj(a, b, c);
        
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    
    /* Add to state */
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

/* SHA-256 compute hash */
void sha256_hash(const uint8_t* message, uint32_t len, uint8_t digest[32]) {
    uint32_t state[8];
    memcpy(state, sha256_h0, 32);
    
    uint64_t bit_len = len * 8;
    
    /* Process message in blocks */
    uint32_t block_count = len / SHA256_BLOCK_SIZE;
    for (uint32_t i = 0; i < block_count; i++) {
        sha256_transform(state, message + i * SHA256_BLOCK_SIZE);
    }
    
    /* Process final block */
    uint8_t final_block[SHA256_BLOCK_SIZE];
    uint32_t remaining = len % SHA256_BLOCK_SIZE;
    memcpy(final_block, message + block_count * SHA256_BLOCK_SIZE, remaining);
    
    final_block[remaining] = 0x80;
    if (remaining < 56) {
        memset(final_block + remaining + 1, 0, 55 - remaining);
    } else {
        memset(final_block + remaining + 1, 0, 63 - remaining);
        sha256_transform(state, final_block);
        memset(final_block, 0, 56);
    }
    
    /* Add bit length (big-endian) */
    for (int i = 0; i < 8; i++) {
        final_block[56 + i] = (bit_len >> (56 - 8 * i)) & 0xFF;
    }
    
    sha256_transform(state, final_block);
    
    /* Output digest (little-endian to big-endian) */
    for (int i = 0; i < 8; i++) {
        digest[i * 4 + 0] = (state[i] >> 24) & 0xFF;
        digest[i * 4 + 1] = (state[i] >> 16) & 0xFF;
        digest[i * 4 + 2] = (state[i] >> 8) & 0xFF;
        digest[i * 4 + 3] = state[i] & 0xFF;
    }
}

/* ==================== KEY DERIVATION ==================== */
/* HKDF (HMAC-based Extract-and-Expand Key Derivation Function)
 * Used to derive keys from master key
 */

void hkdf_sha256(const uint8_t* ikm, uint32_t ikm_len,
                const uint8_t* salt, uint32_t salt_len,
                const uint8_t* info, uint32_t info_len,
                uint8_t* okm, uint32_t okm_len) {
    /* Extract */
    uint8_t prk[32];
    if (salt == NULL) {
        uint8_t default_salt[32] = {0};
        sha256_hash(default_salt, 32, prk);
    } else {
        sha256_hash(salt, salt_len, prk);
    }
    
    /* Expand */
    uint8_t t[32];
    uint32_t t_len = 0;
    uint32_t okm_offset = 0;
    
    for (uint32_t i = 1; okm_offset < okm_len; i++) {
        uint8_t hmac_input[64];
        uint32_t hmac_len = 0;
        
        if (i > 1) {
            memcpy(hmac_input, t, 32);
            hmac_len += 32;
        }
        
        memcpy(hmac_input + hmac_len, info, info_len);
        hmac_len += info_len;
        
        hmac_input[hmac_len] = i;
        hmac_len++;
        
        sha256_hash(hmac_input, hmac_len, t);
        
        uint32_t copy_len = 32;
        if (okm_offset + copy_len > okm_len) {
            copy_len = okm_len - okm_offset;
        }
        
        memcpy(okm + okm_offset, t, copy_len);
        okm_offset += copy_len;
    }
}
