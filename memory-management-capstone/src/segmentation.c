#include "segmentation.h"
#include "memory_manager.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

// Maximum number of segments
#define MAX_SEGMENTS 1024
#define SEGMENT_NAME_LEN 64

// Segment descriptor
typedef struct {
    char name[SEGMENT_NAME_LEN];
    void *base;
    size_t limit;
    int permissions; // 1 = read, 2 = write, 3 = read/write
    pthread_t owner; // owning thread (0 if not owner)
    int ref_count;   // number of attachments
    int allocated;   // 1 if this descriptor is in use
} SegmentDescriptor;

// Segmentation module state
static SegmentDescriptor segment_table[MAX_SEGMENTS];
static pthread_rwlock_t segment_rwlock = PTHREAD_RWLOCK_INITIALIZER;

// Initialize the segmentation module
int segmentation_init(size_t total_ram) {
    (void)total_ram; // unused, but kept for API consistency
    int ret = pthread_rwlock_init(&segment_rwlock, NULL);
    if (ret != 0) {
        LOG_ERROR("Failed to initialize segmentation rwlock: %s", strerror(ret));
        return -1;
    }

    // Clear the segment table
    for (int i = 0; i < MAX_SEGMENTS; i++) {
        segment_table[i].allocated = 0;
        segment_table[i].base = NULL;
        segment_table[i].limit = 0;
        segment_table[i].permissions = 0;
        segment_table[i].owner = 0;
        segment_table[i].ref_count = 0;
        memset(segment_table[i].name, 0, SEGMENT_NAME_LEN);
    }

    LOG_INFO("Segmentation module initialized");
    return 0;
}

// Cleanup the segmentation module
void segmentation_cleanup() {
    // Free all allocated segments
    pthread_rwlock_wrlock(&segment_rwlock);
    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (segment_table[i].allocated && segment_table[i].base) {
            mem_free(segment_table[i].base);
            segment_table[i].base = NULL;
            segment_table[i].limit = 0;
            segment_table[i].allocated = 0;
        }
    }
    pthread_rwlock_unlock(&segment_rwlock);
    pthread_rwlock_destroy(&segment_rwlock);
    LOG_INFO("Segmentation module cleaned up");
}

// Create a named segment
int create_named_segment(const char* name, size_t size) {
    if (!name || strlen(name) >= SEGMENT_NAME_LEN || size == 0) {
        LOG_ERROR("Invalid segment name or size");
        return -1;
    }

    // Align size to page boundary (4KB) for consistency
    size_t aligned_size = (size + 4095) & ~(size_t)4095;
    if (aligned_size == 0) {
        aligned_size = 4096;
    }

    pthread_rwlock_wrlock(&segment_rwlock);

    // Check if segment already exists
    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (segment_table[i].allocated && strcmp(segment_table[i].name, name) == 0) {
            pthread_rwlock_unlock(&segment_rwlock);
            LOG_ERROR("Segment '%s' already exists", name);
            return -1;
        }
    }

    // Find a free slot
    int slot = -1;
    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (!segment_table[i].allocated) {
            slot = i;
            break;
        }
    }

    if (slot == -1) {
        pthread_rwlock_unlock(&segment_rwlock);
        LOG_ERROR("Segment table full");
        return -1;
    }

    // Allocate memory for the segment using the contiguous allocator
    void *mem = mem_alloc(aligned_size);
    if (!mem) {
        pthread_rwlock_unlock(&segment_rwlock);
        LOG_ERROR("Failed to allocate memory for segment '%s'", name);
        return -1;
    }

    // Initialize the segment descriptor
    strncpy(segment_table[slot].name, name, SEGMENT_NAME_LEN - 1);
    segment_table[slot].name[SEGMENT_NAME_LEN - 1] = '\0';
    segment_table[slot].base = mem;
    segment_table[slot].limit = aligned_size;
    segment_table[slot].permissions = 3; // read/write by default
    segment_table[slot].owner = 0;       // no owner yet
    segment_table[slot].ref_count = 0;
    segment_table[slot].allocated = 1;

    pthread_rwlock_unlock(&segment_rwlock);

    LOG_INFO("Created segment '%s' at %p, size %zu", name, mem, aligned_size);
    return 0;
}

// Attach to a named segment
void* attach_segment(const char* name) {
    if (!name || strlen(name) == 0) {
        LOG_ERROR("Invalid segment name");
        return NULL;
    }

    pthread_rwlock_rdlock(&segment_rwlock);

    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (segment_table[i].allocated && strcmp(segment_table[i].name, name) == 0) {
            // Found the segment
            segment_table[i].ref_count++;
            void *base = segment_table[i].base;
            pthread_rwlock_unlock(&segment_rwlock);
            LOG_INFO("Attached to segment '%s' (ref_count=%d)", name, segment_table[i].ref_count);
            return base;
        }
    }

    pthread_rwlock_unlock(&segment_rwlock);
    LOG_ERROR("Segment '%s' not found", name);
    return NULL;
}

// Detach from a named segment
int detach_segment(const char* name) {
    if (!name || strlen(name) == 0) {
        LOG_ERROR("Invalid segment name");
        return -1;
    }

    pthread_rwlock_wrlock(&segment_rwlock);

    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (segment_table[i].allocated && strcmp(segment_table[i].name, name) == 0) {
            if (segment_table[i].ref_count > 0) {
                segment_table[i].ref_count--;
            }
            // If ref_count reaches zero, we could free the memory, but we choose to keep it allocated
            // until the module is cleaned up or until we implement a destroy function.
            LOG_INFO("Detached from segment '%s' (ref_count=%d)", name, segment_table[i].ref_count);
            pthread_rwlock_unlock(&segment_rwlock);
            return 0;
        }
    }

    pthread_rwlock_unlock(&segment_rwlock);
    LOG_ERROR("Segment '%s' not found", name);
    return -1;
}

// Get segmentation statistics
void segmentation_get_stats(struct SegmentationStats* stats) {
    if (!stats) {
        return;
    }

    pthread_rwlock_rdlock(&segment_rwlock);

    size_t allocated_mem = 0;
    size_t free_mem = 0; // We don't track free memory in the segmentation module; it's managed by the allocator.
    size_t num_segments = 0;
    size_t num_created = 0;
    size_t num_attached = 0;

    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (segment_table[i].allocated) {
            num_created++;
            allocated_mem += segment_table[i].limit;
            if (segment_table[i].ref_count > 0) {
                num_attached++;
            }
            num_segments++;
        }
    }

    stats->total_ram = 0; // Not applicable; we'll set to 0 or leave it to the caller to set.
    stats->allocated_segment_memory = allocated_mem;
    stats->free_segment_memory = free_mem; // Not tracked
    stats->num_segments = num_segments;
    stats->num_created_segments = num_created;
    stats->num_attached_segments = num_attached;

    pthread_rwlock_unlock(&segment_rwlock);
}