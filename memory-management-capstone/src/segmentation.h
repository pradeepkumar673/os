#ifndef SEGMENTATION_H
#define SEGMENTATION_H

#include <stddef.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize the segmentation module
int segmentation_init(size_t total_ram);
void segmentation_cleanup();

// Create a named segment
int create_named_segment(const char* name, size_t size);
// Attach to a named segment (returns pointer to the segment's memory)
void* attach_segment(const char* name);
// Detach from a named segment
int detach_segment(const char* name);

// Get segmentation statistics (if needed)
void segmentation_get_stats(struct SegmentationStats* stats);

// Statistics structure for segmentation
typedef struct {
    size_t total_ram;
    size_t allocated_segment_memory;
    size_t free_segment_memory;
    size_t num_segments;
    size_t num_created_segments;
    size_t num_attached_segments;
} SegmentationStats;

#ifdef __cplusplus
}
#endif

#endif // SEGMENTATION_H