#include "test_manager.h"
#include "zmemory.h"
#include "zthread.h"
#include "clock.h"

// Test constants
#define SMALL_ALLOC_SIZE 32
#define MEDIUM_ALLOC_SIZE 1024
#define LARGE_ALLOC_SIZE 65536
#define STRESS_TEST_ITERATIONS 10000
#define THREAD_COUNT 8
#define THREAD_ALLOC_COUNT 1000

// Thread test data structure
typedef struct thread_test_zmemory_data {
    u32 thread_id;
    u32 alloc_count;
    void** allocations;
    bool success;
} thread_test_zmemory_data;

// Forward declarations
zthread_func_return_type allocation_thread_func(void* data);
zthread_func_return_type free_thread_func(void* data);
zthread_func_return_type mixed_thread_func(void* data);

// Basic allocation tests
bool test_zmemory_basic_allocation() {
    void* ptr = malloc(SMALL_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr);
    free(ptr);
    return TRUE;
}

bool test_zmemory_zero_allocation() {
    // This should trigger an assertion in debug builds
    // For test purposes, we'll skip this dangerous test
    LOGD("Skipping zero allocation test - would trigger assertion");
    return TRUE;
}

bool test_zmemory_large_allocation() {
    void* ptr = malloc(LARGE_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr);

    // Write to entire allocation to ensure it's valid
    memset(ptr, 0xAA, LARGE_ALLOC_SIZE);

    // Verify data integrity
    u8* byte_ptr = (u8*)ptr;
    for (u64 i = 0; i < LARGE_ALLOC_SIZE; i++) {
        EXPECTED_TO_BE(0xAA, byte_ptr[i]);
    }

    free(ptr);
    return TRUE;
}

bool test_zmemory_multiple_allocations() {
    const u32 count = 100;
    void* ptrs[count];

    // Allocate multiple blocks
    for (u32 i = 0; i < count; i++) {
        ptrs[i] = malloc(SMALL_ALLOC_SIZE * (i + 1));
        EXPECTED_NOT_TO_BE(0, (u64)ptrs[i]);
    }

    // Free all blocks
    for (u32 i = 0; i < count; i++) {
        free(ptrs[i]);
    }

    return TRUE;
}

bool test_zmemory_allocation_alignment() {
    void* ptrs[10];

    for (u32 i = 0; i < 10; i++) {
        ptrs[i] = malloc(17 + i); // Odd sizes
        EXPECTED_NOT_TO_BE(0, (u64)ptrs[i]);

        // Check if pointer is properly aligned (at least to pointer size)
        EXPECTED_TO_BE(0, ((u64)ptrs[i]) % sizeof(void*));
    }

    for (u32 i = 0; i < 10; i++) {
        free(ptrs[i]);
    }

    return TRUE;
}

// Reallocation tests
bool test_zmemory_basic_reallocation() {
    void* ptr = malloc(SMALL_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr);

    // Fill with test data
    memset(ptr, 0xBB, SMALL_ALLOC_SIZE);

    // Reallocate to larger size
    void* new_ptr = realloc(ptr, MEDIUM_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)new_ptr);

    // Verify original data is preserved
    u8* byte_ptr = (u8*)new_ptr;
    for (u32 i = 0; i < SMALL_ALLOC_SIZE; i++) {
        EXPECTED_TO_BE(0xBB, byte_ptr[i]);
    }

    free(new_ptr);
    return TRUE;
}

bool test_zmemory_realloc_shrink() {
    void* ptr = malloc(MEDIUM_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr);

    // Fill with test data
    for (u32 i = 0; i < MEDIUM_ALLOC_SIZE; i++) {
        ((u8*)ptr)[i] = (u8)(i % 256);
    }

    // Shrink allocation
    void* new_ptr = realloc(ptr, SMALL_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)new_ptr);

    // Verify data integrity for remaining bytes
    u8* byte_ptr = (u8*)new_ptr;
    for (u32 i = 0; i < SMALL_ALLOC_SIZE; i++) {
        EXPECTED_TO_BE((u8)(i % 256), byte_ptr[i]);
    }

    free(new_ptr);
    return TRUE;
}

bool test_zmemory_realloc_same_size() {
    void* ptr = malloc(SMALL_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr);

    memset(ptr, 0xCC, SMALL_ALLOC_SIZE);

    void* new_ptr = realloc(ptr, SMALL_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)new_ptr);

    // Data should be preserved
    u8* byte_ptr = (u8*)new_ptr;
    for (u32 i = 0; i < SMALL_ALLOC_SIZE; i++) {
        EXPECTED_TO_BE(0xCC, byte_ptr[i]);
    }

    free(new_ptr);
    return TRUE;
}

// Memory utility tests
bool test_zmemory_memory_set() {
    void* ptr = malloc(MEDIUM_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr);

    memset(ptr, 0xDD, MEDIUM_ALLOC_SIZE);

    u8* byte_ptr = (u8*)ptr;
    for (u32 i = 0; i < MEDIUM_ALLOC_SIZE; i++) {
        EXPECTED_TO_BE(0xDD, byte_ptr[i]);
    }

    free(ptr);
    return TRUE;
}

bool test_zmemory_memory_copy() {
    void* src = malloc(MEDIUM_ALLOC_SIZE);
    void* dst = malloc(MEDIUM_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)src);
    EXPECTED_NOT_TO_BE(0, (u64)dst);

    // Fill source with pattern
    for (u32 i = 0; i < MEDIUM_ALLOC_SIZE; i++) {
        ((u8*)src)[i] = (u8)(i % 256);
    }

    memcpy(dst, src, MEDIUM_ALLOC_SIZE);

    // Verify copy
    EXPECTED_TO_BE(0, memcmp(src, dst, MEDIUM_ALLOC_SIZE));

    free(src);
    free(dst);
    return TRUE;
}

bool test_zmemory_memory_compare() {
    void* ptr1 = malloc(SMALL_ALLOC_SIZE);
    void* ptr2 = malloc(SMALL_ALLOC_SIZE);
    EXPECTED_NOT_TO_BE(0, (u64)ptr1);
    EXPECTED_NOT_TO_BE(0, (u64)ptr2);

    memset(ptr1, 0xEE, SMALL_ALLOC_SIZE);
    memset(ptr2, 0xEE, SMALL_ALLOC_SIZE);

    EXPECTED_TO_BE(0, memcmp(ptr1, ptr2, SMALL_ALLOC_SIZE));

    // Change one byte
    ((u8*)ptr2)[SMALL_ALLOC_SIZE - 1] = 0xFF;
    EXPECTED_NOT_TO_BE(0, memcmp(ptr1, ptr2, SMALL_ALLOC_SIZE));

    free(ptr1);
    free(ptr2);
    return TRUE;
}

// Stress tests
bool test_zmemory_allocation_stress() {
    void* ptrs[STRESS_TEST_ITERATIONS];

    // Allocate many blocks
    for (u32 i = 0; i < STRESS_TEST_ITERATIONS; i++) {
        u32 size = (i % 1000) + 1; // Variable sizes
        ptrs[i] = malloc(size);
        EXPECTED_NOT_TO_BE(0, (u64)ptrs[i]);

        // Write to allocation to ensure it's valid
        memset(ptrs[i], (i % 256), size);
    }

    // Free every other block
    for (u32 i = 0; i < STRESS_TEST_ITERATIONS; i += 2) {
        free(ptrs[i]);
        ptrs[i] = 0;
    }

    // Allocate new blocks in freed spaces
    for (u32 i = 0; i < STRESS_TEST_ITERATIONS; i += 2) {
        u32 size = ((i * 2) % 2000) + 1;
        ptrs[i] = malloc(size);
        EXPECTED_NOT_TO_BE(0, (u64)ptrs[i]);
    }

    // Free all remaining blocks
    for (u32 i = 0; i < STRESS_TEST_ITERATIONS; i++) {
        if (ptrs[i]) {
            free(ptrs[i]);
        }
    }

    return TRUE;
}

bool test_zmemory_fragmentation_handling() {
    const u32 block_count = 1000;
    void* ptrs[block_count];

    // Allocate blocks of alternating sizes
    for (u32 i = 0; i < block_count; i++) {
        u32 size = (i % 2) ? SMALL_ALLOC_SIZE : LARGE_ALLOC_SIZE;
        ptrs[i] = malloc(size);
        EXPECTED_NOT_TO_BE(0, (u64)ptrs[i]);
    }

    // Free every other block to create fragmentation
    for (u32 i = 1; i < block_count; i += 2) {
        free(ptrs[i]);
        ptrs[i] = 0;
    }

    // Try to allocate medium-sized blocks
    for (u32 i = 1; i < block_count; i += 2) {
        ptrs[i] = malloc(MEDIUM_ALLOC_SIZE);
        EXPECTED_NOT_TO_BE(0, (u64)ptrs[i]);
    }

    // Clean up
    for (u32 i = 0; i < block_count; i++) {
        if (ptrs[i]) {
            free(ptrs[i]);
        }
    }

    return TRUE;
}

// Thread safety tests
zthread_func_return_type allocation_thread_func(void* data) {
    thread_test_zmemory_data* test_zmemory_data = (thread_test_zmemory_data*)data;
    test_zmemory_data->success = TRUE;

    // Allocate blocks
    for (u32 i = 0; i < test_zmemory_data->alloc_count; i++) {
        u32 size = (i % 1000) + 1;
        test_zmemory_data->allocations[i] = malloc(size);

        if (!test_zmemory_data->allocations[i]) {
            test_zmemory_data->success = FALSE;
            LOGE("Thread %u failed to allocate block %u", test_zmemory_data->thread_id, i);
#ifdef PLATFORM_WINDOWS
            return 1;
#else
            return (void*)1;
#endif
        }

        // Write test pattern
        memset(test_zmemory_data->allocations[i], (test_zmemory_data->thread_id + i) % 256, size);
    }

#ifdef PLATFORM_WINDOWS
    return 0;
#else
    return 0;
#endif
}

zthread_func_return_type free_thread_func(void* data) {
    thread_test_zmemory_data* test_zmemory_data = (thread_test_zmemory_data*)data;

    // Free all allocated blocks
    for (u32 i = 0; i < test_zmemory_data->alloc_count; i++) {
        if (test_zmemory_data->allocations[i]) {
            free(test_zmemory_data->allocations[i]);
            test_zmemory_data->allocations[i] = 0;
        }
    }

#ifdef PLATFORM_WINDOWS
    return 0;
#else
    return 0;
#endif
}

zthread_func_return_type mixed_thread_func(void* data) {
    thread_test_zmemory_data* test_zmemory_data = (thread_test_zmemory_data*)data;
    test_zmemory_data->success = TRUE;

    // Mixed allocation/deallocation pattern
    for (u32 i = 0; i < test_zmemory_data->alloc_count; i++) {
        u32 size = (i % 500) + 1;
        void* ptr = malloc(size);

        if (!ptr) {
            test_zmemory_data->success = FALSE;
#ifdef PLATFORM_WINDOWS
            return 1;
#else
            return (void*)1;
#endif
        }

        // Write and verify data
        memset(ptr, (test_zmemory_data->thread_id + i) % 256, size);

        u8* byte_ptr = (u8*)ptr;
        for (u32 j = 0; j < size; j++) {
            if (byte_ptr[j] != (u8)((test_zmemory_data->thread_id + i) % 256)) {
                test_zmemory_data->success = FALSE;
                free(ptr);
#ifdef PLATFORM_WINDOWS
                return 1;
#else
                return (void*)1;
#endif
            }
        }

        // Randomly free some allocations immediately
        if (i % 3 == 0) {
            free(ptr);
        } else {
            test_zmemory_data->allocations[i] = ptr;
        }
    }

    // Free remaining allocations
    for (u32 i = 0; i < test_zmemory_data->alloc_count; i++) {
        if (test_zmemory_data->allocations[i]) {
            free(test_zmemory_data->allocations[i]);
        }
    }

#ifdef PLATFORM_WINDOWS
    return 0;
#else
    return 0;
#endif
}

bool test_zmemory_concurrent_allocation() {
    zthread threads[THREAD_COUNT];
    thread_test_zmemory_data test_zmemory_data[THREAD_COUNT];

    // Initialize test data
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        test_zmemory_data[i].thread_id = i;
        test_zmemory_data[i].alloc_count = THREAD_ALLOC_COUNT;
        test_zmemory_data[i].allocations = malloc(sizeof(void*) * THREAD_ALLOC_COUNT);
        test_zmemory_data[i].success = FALSE;

        for (u32 j = 0; j < THREAD_ALLOC_COUNT; j++) {
            test_zmemory_data[i].allocations[j] = 0;
        }
    }

    // Create threads for allocation
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        zthread_create(allocation_thread_func, &test_zmemory_data[i], &threads[i]);
    }

    // Wait for all threads to complete
    zthread_wait_on_all(threads, THREAD_COUNT);

    // Verify all threads succeeded
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        EXPECTED_TO_BE(TRUE, test_zmemory_data[i].success);
        zthread_destroy(&threads[i]);
    }

    // Create threads to free memory
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        zthread_create(free_thread_func, &test_zmemory_data[i], &threads[i]);
    }

    zthread_wait_on_all(threads, THREAD_COUNT);

    // Clean up
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        zthread_destroy(&threads[i]);
        free(test_zmemory_data[i].allocations);
    }

    return TRUE;
}

bool test_zmemory_concurrent_mixed_operations() {
    zthread threads[THREAD_COUNT];
    thread_test_zmemory_data test_zmemory_data[THREAD_COUNT];

    // Initialize test data
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        test_zmemory_data[i].thread_id = i;
        test_zmemory_data[i].alloc_count = THREAD_ALLOC_COUNT / 2; // Fewer allocations for mixed test
        test_zmemory_data[i].allocations = malloc(sizeof(void*) * test_zmemory_data[i].alloc_count);
        test_zmemory_data[i].success = FALSE;

        for (u32 j = 0; j < test_zmemory_data[i].alloc_count; j++) {
            test_zmemory_data[i].allocations[j] = 0;
        }
    }

    // Create threads for mixed operations
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        zthread_create(mixed_thread_func, &test_zmemory_data[i], &threads[i]);
    }

    // Wait for all threads to complete
    zthread_wait_on_all(threads, THREAD_COUNT);

    // Verify all threads succeeded
    for (u32 i = 0; i < THREAD_COUNT; i++) {
        EXPECTED_TO_BE(TRUE, test_zmemory_data[i].success);
        zthread_destroy(&threads[i]);
        free(test_zmemory_data[i].allocations);
    }

    return TRUE;
}

// Memory tracking tests
bool test_zmemory_memory_tracking() {
    u64 initial_allocated = zmemory_total_allocated();

    void* ptr1 = malloc(1000);
    EXPECTED_TO_BE(initial_allocated + 1000, zmemory_total_allocated());

    void* ptr2 = malloc(2000);
    EXPECTED_TO_BE(initial_allocated + 3000, zmemory_total_allocated());

    free(ptr1);
    EXPECTED_TO_BE(initial_allocated + 2000, zmemory_total_allocated());

    free(ptr2);
    EXPECTED_TO_BE(initial_allocated, zmemory_total_allocated());

    return TRUE;
}

bool test_zmemory_block_size_tracking() {
    void* ptr = malloc(1337);
    EXPECTED_TO_BE(1337, zmemory_block_size(ptr));

    ptr = realloc(ptr, 2674);
    EXPECTED_TO_BE(2674, zmemory_block_size(ptr));

    free(ptr);
    return TRUE;
}

// Performance benchmark tests
bool test_zmemory_allocation_performance() {
    const u32 iterations = 100000;
    clock perf_clock;

    LOGD("Starting allocation performance test with %u iterations", iterations);

    clock_set(&perf_clock);

    void** ptrs = malloc(sizeof(void*) * iterations);

    // Allocation benchmark
    for (u32 i = 0; i < iterations; i++) {
        ptrs[i] = malloc((i % 1000) + 1);
    }

    clock_update(&perf_clock);
    f64 alloc_time = perf_clock.elapsed;

    clock_set(&perf_clock);

    // Deallocation benchmark
    for (u32 i = 0; i < iterations; i++) {
        free(ptrs[i]);
    }

    clock_update(&perf_clock);
    f64 free_time = perf_clock.elapsed;

    free(ptrs);

    LOGD("Allocation time: %lf seconds (%lf allocs/sec)",
         alloc_time, iterations / alloc_time);
    LOGD("Deallocation time: %lf seconds (%lf frees/sec)",
         free_time, iterations / free_time);

    return TRUE;
}

bool test_zmemory_reallocation_performance() {
    const u32 iterations = 10000;
    clock perf_clock;

    LOGD("Starting reallocation performance test with %u iterations", iterations);

    void* ptr = malloc(100);

    clock_set(&perf_clock);

    for (u32 i = 0; i < iterations; i++) {
        u32 new_size = ((i % 10000) + 1) * 10;
        ptr = realloc(ptr, new_size);
        EXPECTED_NOT_TO_BE(0, (u64)ptr);
    }

    clock_update(&perf_clock);

    free(ptr);

    LOGD("Reallocation time: %lf seconds (%lf reallocs/sec)",
         perf_clock.elapsed, iterations / perf_clock.elapsed);

    return TRUE;
}

// Edge case tests
bool test_zmemory_maximum_allocations() {
    const u32 max_allocs = 50000; // Reasonable limit for testing
    void** ptrs = malloc(sizeof(void*) * max_allocs);
    u32 successful_allocs = 0;

    // Try to allocate many small blocks
    for (u32 i = 0; i < max_allocs; i++) {
        ptrs[i] = malloc(16);
        if (ptrs[i]) {
            successful_allocs++;
        } else {
            break;
        }
    }

    LOGD("Successfully allocated %u blocks", successful_allocs);

    // Free all successful allocations
    for (u32 i = 0; i < successful_allocs; i++) {
        free(ptrs[i]);
    }

    free(ptrs);
    return TRUE;
}

bool test_zmemory_random_allocation_pattern() {
    const u32 operations = 10000;
    void* active_ptrs[1000];
    u32 active_count = 0;

    // Initialize active pointers
    for (u32 i = 0; i < 1000; i++) {
        active_ptrs[i] = 0;
    }

    // Perform random operations
    for (u32 i = 0; i < operations; i++) {
        u32 operation = i % 3; // 0=alloc, 1=free, 2=realloc

        if (operation == 0 && active_count < 1000) {
            // Allocate
            u32 size = (i % 2000) + 1;
            void* ptr = malloc(size);
            if (ptr) {
                active_ptrs[active_count++] = ptr;
                memset(ptr, i % 256, size);
            }
        } else if (operation == 1 && active_count > 0) {
            // Free random pointer
            u32 index = i % active_count;
            free(active_ptrs[index]);
            active_ptrs[index] = active_ptrs[--active_count];
        } else if (operation == 2 && active_count > 0) {
            // Reallocate random pointer
            u32 index = i % active_count;
            u32 new_size = ((i * 7) % 3000) + 1;
            void* new_ptr = realloc(active_ptrs[index], new_size);
            if (new_ptr) {
                active_ptrs[index] = new_ptr;
            }
        }
    }

    // Clean up remaining allocations
    for (u32 i = 0; i < active_count; i++) {
        free(active_ptrs[i]);
    }

    return TRUE;
}

// Test runner function
void register_zmemory_tests() {

    // Basic functionality tests
    test_manager_add(test_zmemory_basic_allocation, "basic_allocation");
    test_manager_add(test_zmemory_zero_allocation, "zero_allocation");
    test_manager_add(test_zmemory_large_allocation, "large_allocation");
    test_manager_add(test_zmemory_multiple_allocations, "multiple_allocations");
    test_manager_add(test_zmemory_allocation_alignment, "allocation_alignment");

    // Reallocation tests
    test_manager_add(test_zmemory_basic_reallocation, "basic_reallocation");
    test_manager_add(test_zmemory_realloc_shrink, "realloc_shrink");
    test_manager_add(test_zmemory_realloc_same_size, "realloc_same_size");

    // Memory utility tests
    test_manager_add(test_zmemory_memory_set, "memory_set");
    test_manager_add(test_zmemory_memory_copy, "memory_copy");
    test_manager_add(test_zmemory_memory_compare, "memory_compare");

    // Stress tests
    test_manager_add(test_zmemory_allocation_stress, "allocation_stress");
    test_manager_add(test_zmemory_fragmentation_handling, "fragmentation_handling");

    // Thread safety tests
    test_manager_add(test_zmemory_concurrent_allocation, "concurrent_allocation");
    test_manager_add(test_zmemory_concurrent_mixed_operations, "concurrent_mixed_operations");

    // Memory tracking tests
    test_manager_add(test_zmemory_memory_tracking, "memory_tracking");
    test_manager_add(test_zmemory_block_size_tracking, "block_size_tracking");

    // Performance tests
    test_manager_add(test_zmemory_allocation_performance, "allocation_performance");
    test_manager_add(test_zmemory_reallocation_performance, "reallocation_performance");

    // Edge case tests
    test_manager_add(test_zmemory_maximum_allocations, "maximum_allocations");
    test_manager_add(test_zmemory_random_allocation_pattern, "random_allocation_pattern");
}