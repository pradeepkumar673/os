#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include "memory_manager.h"

// Stress test parameters
#define NUM_THREADS 20
#define ALLOC_CHANCE 0.7  // 70% chance to allocate, 30% to free
#define MAX_ALLOC_SIZE (1024 * 1024)  // 1MB max allocation
#define MIN_ALLOC_SIZE 4096           // 4KB min allocation
#define TEST_DURATION_SEC 30          // Run test for 30 seconds

// Global variables
static volatile int running = 1;
static pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;

// Thread function for stress testing
void* stress_test_thread(void* arg) {
    int thread_id = *(int*)arg;
    free(arg); // We allocated the thread id on the heap

    // Seed random number generator per thread
    srand(time(NULL) ^ thread_id);

    // Keep track of allocations made by this thread to free later
    void* allocs[1024];
    int alloc_count = 0;

    while (running) {
        // Decide whether to allocate or free
        if (alloc_count == 0 || ((double)rand() / RAND_MAX) < ALLOC_CHANCE) {
            // Allocate
            size_t size = MIN_ALLOC_SIZE + (rand() % (MAX_ALLOC_SIZE - MIN_ALLOC_SIZE + 1));
            void* ptr = mem_alloc(size);
            if (ptr) {
                if (alloc_count < 1024) {
                    allocs[alloc_count++] = ptr;
                } else {
                    // If we have too many allocations, free one to make room
                    int idx = rand() % alloc_count;
                    mem_free(allocs[idx]);
                    allocs[idx] = ptr;
                }
            }
        } else if (alloc_count > 0) {
            // Free a random allocation
            int idx = rand() % alloc_count;
            mem_free(allocs[idx]);
            // Move the last allocation to this slot
            allocs[idx] = allocs[--alloc_count];
        }

        // Sleep a bit to avoid hogging the CPU
        usleep(1000); // 1ms
    }

    // Free any remaining allocations
    for (int i = 0; i < alloc_count; i++) {
        mem_free(allocs[i]);
    }

    pthread_mutex_lock(&print_lock);
    printf("Thread %d finished\n", thread_id);
    pthread_mutex_unlock(&print_lock);

    return NULL;
}

int main() {
    printf("Starting memory manager stress test with %d threads for %d seconds...\n", NUM_THREADS, TEST_DURATION_SEC);

    // Initialize memory manager with 512 MB
    if (init_memory_manager(512 * 1024 * 1024) != 0) {
        fprintf(stderr, "Failed to initialize memory manager\n");
        return 1;
    }

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // Create threads
    for (int i = 0; i < NUM_THREADS; i++) {
        int* id = malloc(sizeof(int));
        *id = i;
        if (pthread_create(&threads[i], NULL, stress_test_thread, id) != 0) {
            perror("Failed to create thread");
            free(id);
        }
    }

    // Run for TEST_DURATION_SEC seconds
    sleep(TEST_DURATION_SEC);
    running = 0;

    // Wait for threads to finish
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    // Print final statistics
    struct MemoryStats stats;
    get_memory_stats(&stats);
    printf("\n=== Final Statistics ===\n");
    printf("Total RAM: %zu MB\n", stats.total_ram / (1024*1024));
    printf("Allocated Memory: %zu MB\n", stats.allocated_memory / (1024*1024));
    printf("Free Memory: %zu MB\n", stats.free_memory / (1024*1024));
    printf("Allocation Count: %zu\n", stats.allocation_count);
    printf("Deallocation Count: %zu\n", stats.deallocation_count);
    printf("Compaction Count: %zu\n", stats.compaction_count);
    printf("Fragmentation Percentage: %.2f%%\n", stats.fragmentation_percentage);
    printf("Page Fault Count: %zu\n", stats.page_fault_count);
    printf("Swap In Count: %zu\n", stats.swap_in_count);
    printf("Swap Out Count: %zu\n", stats.swap_out_count);

    // Cleanup
    cleanup_memory_manager();

    printf("Stress test completed.\n");
    return 0;
}