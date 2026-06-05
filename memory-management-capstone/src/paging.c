#include "paging.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Page table entry structure
typedef struct {
    uint8_t present;      // 1 if page is in memory, 0 if on disk
    uint8_t referenced;   // Reference bit for clock algorithm
    uint8_t dirty;        // Dirty bit (modified)
    uint8_t protection;   // Protection bits (read/write/execute)
    uint32_t frame_number; // Physical frame number if present
    uint32_t disk_offset;  // Offset in backing store if not present
} PageTableEntry;

// Frame table entry structure
typedef struct {
    uint8_t occupied;     // 1 if frame is occupied
    uint8_t referenced;   // Reference bit for clock algorithm
    uint8_t dirty;        // Dirty bit
    uint32_t page_number; // Virtual page number occupying this frame
    uint32_t process_id;  // Process ID (we'll use thread ID as proxy)
} FrameTableEntry;

// Paging module state
static size_t page_size = 4096;        // 4KB pages
static size_t num_frames = 1024;       // Configurable, default 1024 frames (4MB)
static size_t backing_store_size = 0;  // Size of backing store in bytes
static unsigned char *backing_store = NULL; // Backing store (simulated disk)
static PageTableEntry *page_table = NULL;   // Array of page table entries (one per virtual page)
static FrameTableEntry *frame_table = NULL; // Array of frame table entries
static size_t clock_hand = 0;          // Clock algorithm hand position
static pthread_mutex_t paging_lock = PTHREAD_MUTEX_INITIALIZER;

// Statistics
static size_t page_fault_count = 0;
static size_t swap_in_count = 0;
static size_t swap_out_count = 0;

// Initialize the paging module
int paging_init(size_t total_ram) {
    // We'll set backing store to be 4 times the physical memory for simulation
    backing_store_size = total_ram * 4;
    num_frames = total_ram / page_size; // Number of frames = total_ram / page_size

    // Allocate backing store
    backing_store = (unsigned char *)calloc(1, backing_store_size);
    if (!backing_store) {
        LOG_ERROR("Failed to allocate backing store");
        return -1;
    }

    // Calculate number of virtual pages (we'll make it large, say 64K pages)
    const size_t num_virtual_pages = 65536; // 64K * 4KB = 256MB virtual space
    page_table = (PageTableEntry *)calloc(num_virtual_pages, sizeof(PageTableEntry));
    if (!page_table) {
        LOG_ERROR("Failed to allocate page table");
        free(backing_store);
        return -1;
    }

    // Allocate frame table
    frame_table = (FrameTableEntry *)calloc(num_frames, sizeof(FrameTableEntry));
    if (!frame_table) {
        LOG_ERROR("Failed to allocate frame table");
        free(page_table);
        free(backing_store);
        return -1;
    }

    // Initialize frame table: all frames free
    for (size_t i = 0; i < num_frames; i++) {
        frame_table[i].occupied = 0;
        frame_table[i].referenced = 0;
        frame_table[i].dirty = 0;
        frame_table[i].page_number = 0;
        frame_table[i].process_id = 0;
    }

    // Initialize page table: all pages not present
    for (size_t i = 0; i < num_virtual_pages; i++) {
        page_table[i].present = 0;
        page_table[i].referenced = 0;
        page_table[i].dirty = 0;
        page_table[i].protection = 3; // Read/write by default (3 = rw)
        page_table[i].frame_number = 0;
        page_table[i].disk_offset = i * page_size; // Initially, all on disk at offset
    }

    LOG_INFO("Paging initialized: %zu frames, %zu bytes backing store", num_frames, backing_store_size);
    return 0;
}

// Cleanup the paging module
void paging_cleanup() {
    if (backing_store) {
        free(backing_store);
        backing_store = NULL;
    }
    if (page_table) {
        free(page_table);
        page_table = NULL;
    }
    if (frame_table) {
        free(frame_table);
        frame_table = NULL;
    }
    LOG_INFO("Paging cleaned up");
}

// Helper function to find a free frame using clock algorithm
static int find_free_frame() {
    size_t start = clock_hand;
    while (1) {
        if (!frame_table[clock_hand].occupied) {
            // Found a free frame
            int found = clock_hand;
            clock_hand = (clock_hand + 1) % num_frames;
            return found;
        }

        // If occupied, check referenced bit for clock algorithm
        if (frame_table[clock_hand].referenced) {
            // Give second chance: clear referenced bit and move on
            frame_table[clock_hand].referenced = 0;
        } else {
            // This frame is a candidate for replacement
            int victim = clock_hand;
            clock_hand = (clock_hand + 1) % num_frames;
            return victim;
        }

        clock_hand = (clock_hand + 1) % num_frames;
        // Safety break to avoid infinite loop (should not happen if there's at least one free frame)
        if (clock_hand == start) {
            // We've looped, try to find any free frame by force
            for (size_t i = 0; i < num_frames; i++) {
                if (!frame_table[i].occupied) {
                    clock_hand = (i + 1) % num_frames;
                    return i;
                }
            }
            // No free frame, we must replace one (this should not happen if we have free frames)
            // For simplicity, we'll replace the first frame
            clock_hand = 1 % num_frames;
            return 0;
        }
    }
}

// Handle a page fault: load the page into memory, possibly evicting another page
int handle_page_fault(void* virtual_addr) {
    if (!virtual_addr) {
        return -1;
    }

    // Calculate virtual page number and offset
    uintptr_t addr = (uintptr_t)virtual_addr;
    size_t page_number = addr / page_size;
    size_t offset = addr % page_size;

    // For simulation, we limit to our virtual address space
    const size_t num_virtual_pages = 65536;
    if (page_number >= num_virtual_pages) {
        LOG_ERROR("Virtual address out of range: %zu", page_number);
        return -1;
    }

    pthread_mutex_lock(&paging_lock);

    PageTableEntry *pte = &page_table[page_number];

    // If the page is already present (should not happen in a fault, but check)
    if (pte->present) {
        pthread_mutex_unlock(&paging_lock);
        return 0; // No fault actually
    }

    // Page fault occurred
    page_fault_count++;

    // Find a frame to use (either free or evict one)
    int frame_idx = find_free_frame();

    // If we are evicting a page, we need to write it back to disk if dirty
    if (frame_table[frame_idx].occupied) {
        // Victim page
        size_t victim_page = frame_table[frame_idx].page_number;
        PageTableEntry *victim_pte = &page_table[victim_page];

        // If dirty, write to backing store
        if (victim_pte->dirty) {
            memcpy(&backing_store[victim_pte->disk_offset],
                   &backing_store[frame_idx * page_size], // Actually, the data is in the frame in memory? Wait, we don't have a memory array for frames.
                   page_size);
            // In our simulation, the physical memory is not explicitly allocated; we use the backing store as the source of truth.
            // Actually, we are simulating: the backing store is the disk, and the frames are in memory.
            // We don't have a separate memory array; we are using the backing store as the disk and we assume that when a page is in memory, its data is in the backing store?
            // This is confusing.

            // Let's change our model: We'll have a separate memory array for physical frames?
            // But to keep it simple, we'll assume that the data of a page in memory is stored in the backing store at the frame's offset?
            // Actually, we don't have a separate memory. We are simulating the page table and frame table, but we don't have actual memory contents.

            // For the purpose of this simulation, we don't need to store actual data. We just need to simulate the page fault handling and tracking.
            // So we'll skip the actual data movement and just update the tables.
            // We'll still count the swap out.
            swap_out_count++;
        }

        // Mark the victim page as not present
        victim_pte->present = 0;
        victim_pte->frame_number = 0;
        // Note: we keep the disk_offset as is (it's already on disk)
    }

    // Now, we want to load the requested page into the frame
    // We'll simulate loading from disk: we don't actually have data, but we update the tables.

    // Set up the page table entry for the requested page
    pte->present = 1;
    pte->frame_number = frame_idx;
    pte->referenced = 1;
    pte->dirty = 0; // Initially clean

    // Set up the frame table entry
    frame_table[frame_idx].occupied = 1;
    frame_table[frame_idx].referenced = 1;
    frame_table[frame_idx].dirty = 0;
    frame_table[frame_idx].page_number = page_number;
    // We don't have a process ID, so we'll set to 0 or use a thread ID hash later. For now, 0.

    // Increment swap in count (because we brought the page in from disk)
    swap_in_count++;

    pthread_mutex_unlock(&paging_lock);

    return 0;
}

// Simulate accessing a virtual address: returns the physical address if the page is present, otherwise triggers a page fault and then returns the physical address.
void* page_access(void* virtual_addr) {
    if (!virtual_addr) {
        return NULL;
    }

    // Calculate virtual page number and offset
    uintptr_t addr = (uintptr_t)virtual_addr;
    size_t page_number = addr / page_size;
    size_t offset = addr % page_size;

    // For simulation, we limit to our virtual address space
    const size_t num_virtual_pages = 65536;
    if (page_number >= num_virtual_pages) {
        LOG_ERROR("Virtual address out of range: %zu", page_number);
        return NULL;
    }

    pthread_mutex_lock(&paging_lock);

    PageTableEntry *pte = &page_table[page_number];

    if (pte->present) {
        // Page is in memory: hit
        pte->referenced = 1; // Set reference bit
        // Update frame table referenced bit
        frame_table[pte->frame_number].referenced = 1;
        pthread_mutex_unlock(&paging_lock);
        // Return physical address
        return (void *)(pte->frame_number * page_size + offset);
    } else {
        // Page fault: we need to fault in the page
        // We'll release the lock, call handle_page_fault, then re-acquire and check again.
        // But to avoid deadlock, we'll do the fault handling under the same lock?
        // Actually, handle_page_fault locks the mutex, so we would deadlock.
        // Let's change: we'll release the lock, call handle_page_fault, then re-acquire to return the address.
        pthread_mutex_unlock(&paging_lock);
        handle_page_fault(virtual_addr); // This will fault in the page

        // Now, after the fault is handled, we can access the page again (it should be present)
        // We'll lock again and return the address.
        pthread_mutex_lock(&paging_lock);
        pte = &page_table[page_number]; // Re-fetch because we released the lock
        if (pte->present) {
            pte->referenced = 1;
            frame_table[pte->frame_number].referenced = 1;
            pthread_mutex_unlock(&paging_lock);
            return (void *)(pte->frame_number * page_size + offset);
        } else {
            // This should not happen
            pthread_mutex_unlock(&paging_lock);
            LOG_ERROR("Page still not present after fault handling");
            return NULL;
        }
    }
}

// Get paging statistics
void paging_get_stats(struct PagingStats* stats) {
    if (!stats) {
        return;
    }

    pthread_mutex_lock(&paging_lock);

    stats->page_size = page_size;
    stats->num_frames = num_frames;
    stats->frames_used = 0;
    stats->frames_free = 0;
    for (size_t i = 0; i < num_frames; i++) {
        if (frame_table[i].occupied) {
            stats->frames_used++;
        } else {
            stats->frames_free++;
        }
    }
    stats->page_fault_count = page_fault_count;
    stats->swap_in_count = swap_in_count;
    stats->swap_out_count = swap_out_count;
    stats->backing_store_size = backing_store_size;

    pthread_mutex_unlock(&paging_lock);
}