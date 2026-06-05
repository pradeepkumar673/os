#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>
#include <pthread.h>
#include "memory_manager.h" // For MemoryBlock structure

// Initialize the allocator with a memory pool of size total_ram
int allocator_init(size_t total_ram);
void allocator_cleanup();

void* allocator_malloc(size_t size);
void allocator_free(void* ptr);
int allocator_compact_memory();
void allocator_get_allocator_stats(struct MemoryStats* stats);

// New function to get the memory map
void allocator_get_memory_map(struct MemoryBlock** blocks, size_t* count);
// Function to free the memory allocated by allocator_get_memory_map
void allocator_free_memory_map(struct MemoryBlock* blocks);

#endif // ALLOCATOR_H