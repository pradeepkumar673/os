#include "allocator.h"
#include "paging.h"
#include "segmentation.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Memory pool structure
typedef struct {
    size_t size;           // Size of the memory pool in bytes
    size_t block_size;     // Size of each block (4KB)
    size_t num_blocks;     // Number of blocks in the pool
    unsigned char *memory; // Pointer to the memory pool
    struct block_meta *free_list_head; // Head of free blocks list
    pthread_mutex_t lock;  // Mutex for thread safety
    // Statistics
    size_t allocation_count;
    size_t deallocation_count;
    size_t compaction_count;
} allocator_t;

// Block metadata for the free list
typedef struct block_meta {
    size_t size;           // Size of the block in bytes
    int is_free;           // 1 if free, 0 if allocated
    struct block_meta *next; // Pointer to next block
    struct block_meta *prev; // Pointer to previous block (for coalescing)
} block_meta_t;

// Global allocator instance
static allocator_t *allocator = NULL;

// Initialize the allocator
int allocator_init(size_t total_ram) {
    if (allocator != NULL) {
        LOG_WARN("Allocator already initialized");
        return -1;
    }

    allocator = (allocator_t *)malloc(sizeof(allocator_t));
    if (!allocator) {
        LOG_ERROR("Failed to allocate memory for allocator");
        return -1;
    }

    allocator->size = total_ram;
    allocator->block_size = 4096; // 4KB blocks
    allocator->num_blocks = total_ram / allocator->block_size;

    // Allocate the memory pool
    allocator->memory = (unsigned char *)calloc(1, total_ram);
    if (!allocator->memory) {
        LOG_ERROR("Failed to allocate memory pool");
        free(allocator);
        allocator = NULL;
        return -1;
    }

    // Initialize the free list with one big block covering the entire pool
    allocator->free_list_head = (block_meta_t *)allocator->memory;
    allocator->free_list_head->size = total_ram;
    allocator->free_list_head->is_free = 1;
    allocator->free_list_head->next = NULL;
    allocator->free_list_head->prev = NULL;

    // Initialize mutex
    if (pthread_mutex_init(&allocator->lock, NULL) != 0) {
        LOG_ERROR("Failed to initialize mutex");
        free(allocator->memory);
        free(allocator);
        allocator = NULL;
        return -1;
    }

    // Initialize statistics
    allocator->allocation_count = 0;
    allocator->deallocation_count = 0;
    allocator->compaction_count = 0;

    LOG_INFO("Allocator initialized with %zu MB RAM", total_ram / (1024*1024));
    return 0;
}

// Cleanup the allocator
void allocator_cleanup() {
    if (allocator) {
        pthread_mutex_destroy(&allocator->lock);
        free(allocator->memory);
        free(allocator);
        allocator = NULL;
        LOG_INFO("Allocator cleaned up");
    }
}

// Helper function to split a block if it's too large
static void split_block(block_meta_t *block, size_t size) {
    if (block->size < size + sizeof(block_meta_t) + allocator->block_size) {
        // Not enough space to split, leave as is
        return;
    }

    // Create a new block for the remaining space
    block_meta_t *new_block = (block_meta_t *)((unsigned char *)block + sizeof(block_meta_t) + size);
    new_block->size = block->size - size - sizeof(block_meta_t);
    new_block->is_free = 1;
    new_block->next = block->next;
    new_block->prev = block;

    if (block->next) {
        block->next->prev = new_block;
    }
    block->next = new_block;
    block->size = size;
}

// Helper function to coalesce adjacent free blocks
static void coalesce_free_blocks() {
    block_meta_t *current = allocator->free_list_head;
    while (current && current->next) {
        if (current->is_free && current->next->is_free) {
            // Merge current and next
            current->size += current->next->size + sizeof(block_meta_t);
            current->next = current->next->next;
            if (current->next) {
                current->next->prev = current;
            }
        } else {
            current = current->next;
        }
    }
}

// Allocate memory using first-fit algorithm
void* allocator_malloc(size_t size) {
    if (!allocator || size == 0) {
        return NULL;
    }

    // Align size to block boundary
    size_t aligned_size = align_to_block(size);
    if (aligned_size < allocator->block_size) {
        aligned_size = allocator->block_size; // Minimum block size
    }

    pthread_mutex_lock(&allocator->lock);

    block_meta_t *current = allocator->free_list_head;
    while (current) {
        if (current->is_free && current->size >= aligned_size) {
            // Found a suitable block
            current->is_free = 0;
            if (current->size > aligned_size + sizeof(block_meta_t)) {
                split_block(current, aligned_size);
            }
            // Update allocation count
            allocator->allocation_count++;
            // Update stats (we'll update in the main memory manager)
            pthread_mutex_unlock(&allocator->lock);
            // Return pointer to the data portion (skip the meta)
            return (void *)((unsigned char *)current + sizeof(block_meta_t));
        }
        current = current->next;
    }

    pthread_mutex_unlock(&allocator->lock);
    return NULL; // No suitable block found
}

// Free memory
void allocator_free(void* ptr) {
    if (!allocator || !ptr) {
        return;
    }

    // Get the block meta from the pointer
    block_meta_t *block = (block_meta_t *)((unsigned char *)ptr - sizeof(block_meta_t));

    pthread_mutex_lock(&allocator->lock);
    block->is_free = 1;
    // Coalesce free blocks to reduce fragmentation
    coalesce_free_blocks();
    // Update deallocation count
    allocator->deallocation_count++;
    pthread_mutex_unlock(&allocator->lock);
}

// Compact memory by moving allocated blocks to one end
int allocator_compact_memory() {
    if (!allocator) {
        return -1;
    }

    pthread_mutex_lock(&allocator->lock);

    // We'll implement a simple compaction: move all allocated blocks to the beginning
    // and keep free space at the end.
    unsigned char *dest = allocator->memory;
    block_meta_t *current = allocator->free_list_head;
    block_meta_t *prev_allocated = NULL;

    while (current) {
        if (!current->is_free) {
            // This block is allocated, we need to move it to dest if it's not already there
            if ((unsigned char *)current > dest) {
                // Move the block data (excluding meta) to dest
                memmove(dest + sizeof(block_meta_t),
                        (unsigned char *)current + sizeof(block_meta_t),
                        current->size);
                // Update the block's meta to point to the new location
                block_meta_t *new_block = (block_meta_t *)dest;
                new_block->size = current->size;
                new_block->is_free = 0;
                new_block->next = current->next;
                new_block->prev = prev_allocated;

                if (prev_allocated) {
                    prev_allocated->next = new_block;
                }
                if (current->next) {
                    current->next->prev = new_block;
                }

                // Update dest to point after this block
                dest += sizeof(block_meta_t) + current->size;
                prev_allocated = new_block;
            } else {
                // Block is already in the correct place
                dest += sizeof(block_meta_t) + current->size;
                prev_allocated = current;
            }
        }
        current = current->next;
    }

    // Now, the free space is from dest to the end of the pool
    // We'll create one big free block at the end
    if (prev_allocated) {
        prev_allocated->next = (block_meta_t *)dest;
        prev_allocated->next->size = allocator->size - (dest - allocator->memory);
        prev_allocated->next->is_free = 1;
        prev_allocated->next->next = NULL;
        prev_allocated->next->prev = prev_allocated;
    } else {
        // All blocks are free, so the entire pool is one free block
        allocator->free_list_head = (block_meta_t *)allocator->memory;
        allocator->free_list_head->size = allocator->size;
        allocator->free_list_head->is_free = 1;
        allocator->free_list_head->next = NULL;
        allocator->free_list_head->prev = NULL;
    }

    // Update the free list head if necessary (it should be the first free block)
    // We'll set the free list head to the first free block we find from the beginning
    block_meta_t *first_free = allocator->free_list_head;
    while (first_free && !first_free->is_free) {
        first_free = first_free->next;
    }
    allocator->free_list_head = first_free;

    // Update compaction count
    allocator->compaction_count++;

    pthread_mutex_unlock(&allocator->lock);

    LOG_INFO("Memory compaction completed");
    return 0;
}

// Get allocator stats
void allocator_get_allocator_stats(struct MemoryStats* stats) {
    if (!allocator || !stats) {
        return;
    }

    pthread_mutex_lock(&allocator->lock);

    size_t allocated = 0;
    size_t free = 0;
    size_t largest_free = 0;
    block_meta_t *current = allocator->free_list_head;

    while (current) {
        if (current->is_free) {
            free += current->size;
            if (current->size > largest_free) {
                largest_free = current->size;
            }
        } else {
            allocated += current->size;
        }
        current = current->next;
    }

    stats->allocated_memory = allocated;
    stats->free_memory = free;
    stats->largest_free_block = largest_free;
    if (free > 0) {
        stats->fragmentation_percentage = ((double)largest_free / free) * 100.0;
    } else {
        stats->fragmentation_percentage = 0.0;
    }
    stats->allocation_count = allocator->allocation_count;
    stats->deallocation_count = allocator->deallocation_count;
    stats->compaction_count = allocator->compaction_count;

    pthread_mutex_unlock(&allocator->lock);
}

// Get memory map: returns an array of MemoryBlock representing each block in the memory pool
void allocator_get_memory_map(struct MemoryBlock** blocks, size_t* count) {
    if (!allocator || !blocks || !count) {
        return;
    }

    pthread_mutex_lock(&allocator->lock);

    // Maximum number of blocks: total size divided by block size (each block at least block_size)
    size_t max_blocks = allocator->size / allocator->block_size;
    // Allocate array for the blocks
    struct MemoryBlock *map = malloc(max_blocks * sizeof(struct MemoryBlock));
    if (!map) {
        pthread_mutex_unlock(&allocator->lock);
        return;
    }

    size_t index = 0;
    unsigned char *ptr = allocator->memory;
    while (ptr < allocator->memory + allocator->size) {
        block_meta_t *meta = (block_meta_t *)ptr;
        map[index].address = (void *)(ptr + sizeof(block_meta_t));
        map[index].size = meta->size;
        map[index].is_free = meta->is_free;
        index++;
        ptr += sizeof(block_meta_t) + meta->size;
    }

    *blocks = map;
    *count = index;

    pthread_mutex_unlock(&allocator->lock);
}

// Function to free the memory allocated by allocator_get_memory_map
void allocator_free_memory_map(struct MemoryBlock* blocks) {
    if (blocks) {
        free(blocks);
    }
}