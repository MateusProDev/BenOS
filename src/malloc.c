/* BenOS - Dynamic Memory Allocation
 * Implements malloc/free with a simple heap allocator
 */

#include "benos.h"

/* ==================== HEAP CONFIGURATION ==================== */
#define HEAP_SIZE (16 * 1024 * 1024) /* 16MB heap */
#define HEAP_START 0x10000000 /* 256MB mark */

/* Block header */
typedef struct block_header {
    uint32_t size;
    uint32_t used;
    struct block_header* next;
} __attribute__((packed)) block_header_t;

/* Heap state */
static uint8_t heap[HEAP_SIZE];
static block_header_t* heap_start = NULL;
static int heap_initialized = 0;

/* ==================== HEAP INITIALIZATION ==================== */
void heap_init(void) {
    if (heap_initialized) return;
    
    heap_start = (block_header_t*)HEAP_START;
    
    /* Initialize first block */
    heap_start->size = HEAP_SIZE - sizeof(block_header_t);
    heap_start->used = 0;
    heap_start->next = NULL;
    
    heap_initialized = 1;
}

/* ==================== MALLOC ==================== */
void* malloc(uint32_t size) {
    if (!heap_initialized) {
        heap_init();
    }
    
    if (size == 0) return NULL;
    
    /* Align size to 8 bytes */
    size = (size + 7) & ~7;
    
    block_header_t* current = heap_start;
    
    while (current != NULL) {
        if (!current->used && current->size >= size) {
            /* Found free block */
            
            /* Split block if too large */
            if (current->size > size + sizeof(block_header_t) + 8) {
                block_header_t* new_block = (block_header_t*)((uint8_t*)current + 
                                                          sizeof(block_header_t) + size);
                
                new_block->size = current->size - size - sizeof(block_header_t);
                new_block->used = 0;
                new_block->next = current->next;
                
                current->size = size;
                current->next = new_block;
            }
            
            current->used = 1;
            return (void*)((uint8_t*)current + sizeof(block_header_t));
        }
        
        current = current->next;
    }
    
    return NULL; /* No free block found */
}

/* ==================== FREE ==================== */
void free(void* ptr) {
    if (ptr == NULL) return;
    
    block_header_t* block = (block_header_t*)((uint8_t*)ptr - sizeof(block_header_t));
    
    if (!block->used) return; /* Already free */
    
    block->used = 0;
    
    /* Merge with next block if free */
    if (block->next != NULL && !block->next->used) {
        block->size += block->next->size + sizeof(block_header_t);
        block->next = block->next->next;
    }
    
    /* Merge with previous block if free (need to find it) */
    block_header_t* prev = heap_start;
    while (prev != NULL && prev->next != block) {
        prev = prev->next;
    }
    
    if (prev != NULL && !prev->used) {
        prev->size += block->size + sizeof(block_header_t);
        prev->next = block->next;
    }
}

/* ==================== CALLOC ==================== */
void* calloc(uint32_t num, uint32_t size) {
    uint32_t total = num * size;
    void* ptr = malloc(total);
    
    if (ptr != NULL) {
        memset(ptr, 0, total);
    }
    
    return ptr;
}

/* ==================== REALLOC ==================== */
void* realloc(void* ptr, uint32_t new_size) {
    if (ptr == NULL) return malloc(new_size);
    if (new_size == 0) {
        free(ptr);
        return NULL;
    }
    
    block_header_t* block = (block_header_t*)((uint8_t*)ptr - sizeof(block_header_t));
    
    /* If new size fits in current block */
    if (new_size <= block->size) {
        return ptr;
    }
    
    /* Allocate new block */
    void* new_ptr = malloc(new_size);
    if (new_ptr == NULL) return NULL;
    
    /* Copy data */
    memcpy(new_ptr, ptr, block->size);
    
    /* Free old block */
    free(ptr);
    
    return new_ptr;
}

/* ==================== HEAP INFO ==================== */
uint32_t heap_get_free(void) {
    if (!heap_initialized) return 0;
    
    uint32_t free = 0;
    block_header_t* current = heap_start;
    
    while (current != NULL) {
        if (!current->used) {
            free += current->size;
        }
        current = current->next;
    }
    
    return free;
}

uint32_t heap_get_used(void) {
    if (!heap_initialized) return 0;
    
    uint32_t used = 0;
    block_header_t* current = heap_start;
    
    while (current != NULL) {
        if (current->used) {
            used += current->size;
        }
        current = current->next;
    }
    
    return used;
}
