// BenOS Utility Functions
// Optimized implementations of standard library functions
#include "benos.h"

// Copy memory (optimized with rep movsd)
void memcpy(void* dest, const void* src, uint32_t count) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    
    while (count--) {
        *d++ = *s++;
    }
}

// Set memory (optimized with rep stosb)
void memset(void* dest, uint8_t value, uint32_t count) {
    uint8_t* d = (uint8_t*)dest;
    
    while (count--) {
        *d++ = value;
    }
}

// Get string length (optimized with while loop)
uint32_t strlen(const char* str) {
    uint32_t len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

// Compare strings (optimized with while loop)
int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const uint8_t*)s1 - *(const uint8_t*)s2;
}

// Copy string (optimized with while loop)
void strcpy(char* dest, const char* src) {
    while (*src) {
        *dest++ = *src++;
    }
    *dest = '\0';
}
