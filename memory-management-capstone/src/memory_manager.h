#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <stddef.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

// Memory Stats structure
typedef struct {
    size_t total_ram;
    size_t allocated_memory;
    size_t free_memory;
    size_t largest_free_block;
    size_t allocation_count;
    size_t deallocation_count;
    size_t compaction_count;
    double fragmentation_percentage;
    size_t page_fault_count;
    size_t swap_in_count;
    size_t swap_out_count;
    size_t active_threads;
} MemoryStats;

// Public memory block structure for the memory map
typedef struct {
    void* address;
    size_t size;
    int is_free; // 1 if free, 0 if allocated
} MemoryBlock;

// Public C API
void* mem_alloc(size_t size);
void mem_free(void* ptr);
int compact_memory();
int init_memory_manager(size_t total_ram);
void cleanup_memory_manager();

// Paging
void* page_access(void* virtual_addr);
int handle_page_fault(void* virtual_addr);

// Segmentation
int create_named_segment(const char* name, size_t size);
void* attach_segment(const char* name);
int detach_segment(const char* name);

// Stats
void get_memory_stats(struct MemoryStats* stats);

// Memory map
void get_memory_map(struct MemoryBlock** blocks, size_t* count);
void free_memory_map(struct MemoryBlock* blocks);

#ifdef __cplusplus
}
#endif

#endif // MEMORY_MANAGER_H