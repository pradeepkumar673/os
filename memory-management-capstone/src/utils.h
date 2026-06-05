#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Simple logging utility
#define LOG_INFO(fmt, ...) \
    do { \
        fprintf(stdout, "[INFO] [%s:%d] " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        fflush(stdout); \
    } while (0)

#define LOG_WARN(fmt, ...) \
    do { \
        fprintf(stderr, "[WARN] [%s:%d] " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        fflush(stderr); \
    } while (0)

#define LOG_ERROR(fmt, ...) \
    do { \
        fprintf(stderr, "[ERROR] [%s:%d] " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        fflush(stderr); \
    } while (0)

// Helper function to get current timestamp in milliseconds
static inline long long get_timestamp_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// Helper function to align size to page boundary (4KB)
static inline size_t align_to_page(size_t size) {
    const size_t page_size = 4096;
    return (size + page_size - 1) & ~(page_size - 1);
}

// Helper function to align size to block boundary (for allocator)
static inline size_t align_to_block(size_t size) {
    const size_t block_size = 4096; // 4KB blocks
    return (size + block_size - 1) & ~(block_size - 1);
}

#endif // UTILS_H