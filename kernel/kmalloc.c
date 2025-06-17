#include "include/kmalloc.h"

// Simple memory allocator for kernel
#define MEMORY_START 0x100000
#define MEMORY_SIZE  0x100000
#define BLOCK_SIZE   16

typedef struct block_header {
    size_t size;
    int is_free;
    struct block_header* next;
} block_header_t;

static block_header_t* first_block = (block_header_t*)MEMORY_START;

void kmem_init(void) {
    first_block->size = MEMORY_SIZE - sizeof(block_header_t);
    first_block->is_free = 1;
    first_block->next = NULL;
}

void* kmalloc(size_t size) {
    block_header_t* current = first_block;
    
    // Align size to block size
    size = (size + BLOCK_SIZE - 1) & ~(BLOCK_SIZE - 1);
    
    while (current) {
        if (current->is_free && current->size >= size) {
            if (current->size > size + sizeof(block_header_t) + BLOCK_SIZE) {
                block_header_t* new_block = (block_header_t*)((char*)current + sizeof(block_header_t) + size);
                new_block->size = current->size - size - sizeof(block_header_t);
                new_block->is_free = 1;
                new_block->next = current->next;
                
                current->size = size;
                current->next = new_block;
            }
            current->is_free = 0;
            return (void*)(current + 1);
        }
        current = current->next;
    }
    return NULL;
}

void kfree(void* ptr) {
    if (!ptr) return;
    
    block_header_t* header = ((block_header_t*)ptr) - 1;
    header->is_free = 1;
    
    // Merge with next block if it's free
    if (header->next && header->next->is_free) {
        header->size += sizeof(block_header_t) + header->next->size;
        header->next = header->next->next;
    }
}