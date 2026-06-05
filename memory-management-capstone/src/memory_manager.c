#include "memory_manager.h"
#include "allocator.h"
#include "paging.h"
#include "segmentation.h"
#include "utils.h"
#include <pthread.h>
#include <string.h>

// Global flag to track if the memory manager is initialized
static int is_initialized = 0;
// Store total RAM for statistics
static size_t total_ram_global = 0;

// Initialize the memory manager
int init_memory_manager(size_t total_ram) {
    if (is_initialized) {
        LOG_WARN("Memory manager already initialized");
        return -1;
    }

    // Store total RAM for stats
    total_ram_global = total_ram;

    // Initialize the allocator (contiguous memory)
    if (allocator_init(total_ram) != 0) {
        LOG_ERROR("Failed to initialize allocator");
        return -1;
    }

    // Initialize the paging module
    if (paging_init(total_ram) != 0) {
        LOG_ERROR("Failed to initialize paging");
        allocator_cleanup();
        return -1;
    }

    // Initialize the segmentation module
    if (segmentation_init(total_ram) != 0) {
        LOG_ERROR("Failed to initialize segmentation");
        paging_cleanup();
        allocator_cleanup();
        return -1;
    }

    is_initialized = 1;
    LOG_INFO("Memory manager initialized with %zu MB RAM", total_ram / (1024*1024));
    return 0;
}

// Cleanup the memory manager
void cleanup_memory_manager() {
    if (!is_initialized) {
        return;
    }

    segmentation_cleanup();
    paging_cleanup();
    allocator_cleanup();
    is_initialized = 0;
    total_ram_global = 0;
    LOG_INFO("Memory manager cleaned up");
}

// Allocate memory using the contiguous allocator
void* mem_alloc(size_t size) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return NULL;
    }
    return allocator_malloc(size);
}

// Free memory using the contiguous allocator
void mem_free(void* ptr) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return;
    }
    allocator_free(ptr);
}

// Compact memory using the contiguous allocator
int compact_memory() {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return -1;
    }
    return allocator_compact_memory();
}

// Paging: access a virtual address (triggers page fault if not present)
void* page_access(void* virtual_addr) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return NULL;
    }
    return paging_page_access(virtual_addr);
}

// Paging: handle a page fault (explicitly)
int handle_page_fault(void* virtual_addr) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return -1;
    }
    return paging_handle_page_fault(virtual_addr);
}

// Segmentation: create a named segment
int create_named_segment(const char* name, size_t size) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return -1;
    }
    return segmentation_create_named_segment(name, size);
}

// Segmentation: attach to a named segment
void* attach_segment(const char* name) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return NULL;
    }
    return segmentation_attach_segment(name);
}

// Segmentation: detach from a named segment
int detach_segment(const char* name) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return -1;
    }
    return segmentation_detach_segment(name);
}

// Get memory stats: aggregate from all modules
void get_memory_stats(struct MemoryStats* stats) {
    if (!is_initialized || !stats) {
        return;
    }

    // Initialize stats to zero
    memset(stats, 0, sizeof(MemoryStats));

    // Set total RAM
    stats->total_ram = total_ram_global;

    // Get allocator stats
    allocator_get_allocator_stats(stats);

    // Get paging stats
    PagingStats paging_stats;
    paging_get_stats(&paging_stats);
    stats->page_fault_count = paging_stats.page_fault_count;
    stats->swap_in_count = paging_stats.swap_in_count;
    stats->swap_out_count = paging_stats.swap_out_count;

    // Get segmentation stats (for logging or if we want to display separately)
    // Note: The segmentation module uses the allocator for its memory, so it's already counted in allocator stats.
    // We'll just get the segmentation stats for completeness but not add to the allocator stats again.
    SegmentationStats seg_stats;
    segmentation_get_stats(&seg_stats);
    // We could add segmentation-specific stats to MemoryStats if we extended the structure, but we don't.
    // For now, we'll just note that we have the segmentation stats available.

    // Active threads: we don't track, so set to 0 (or we could leave it as 0).
    stats->active_threads = 0;

    LOG_DEBUG("Memory stats retrieved");
}

// Get memory map: returns an array of MemoryBlock representing the state of the memory pool
void get_memory_map(struct MemoryBlock** blocks, size_t* count) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        if (blocks) *blocks = NULL;
        if (count) *count = 0;
        return;
    }
    allocator_get_memory_map(blocks, count);
}

// Free the memory allocated by get_memory_map
void free_memory_map(struct MemoryBlock* blocks) {
    if (!is_initialized) {
        LOG_ERROR("Memory manager not initialized");
        return;
    }
    allocator_free_memory_map(blocks);
}