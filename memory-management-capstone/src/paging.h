#ifndef PAGING_H
#define PAGING_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize the paging module
int paging_init(size_t total_ram);
void paging_cleanup();

// Simulate accessing a virtual address
void* page_access(void* virtual_addr);
// Handle a page fault (called by page_access on a miss)
int handle_page_fault(void* virtual_addr);

// Get paging statistics
void paging_get_stats(struct PagingStats* stats);

// Statistics structure for paging
typedef struct {
    size_t page_size;
    size_t num_frames;
    size_t frames_used;
    size_t frames_free;
    size_t page_fault_count;
    size_t swap_in_count;
    size_t swap_out_count;
    size_t backing_store_size;   // in bytes
} PagingStats;

#ifdef __cplusplus
}
#endif

#endif // PAGING_H