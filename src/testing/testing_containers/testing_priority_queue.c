#include "test_manager.h"
#include "priority_queue.h"
#include "zstring.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct {
    i32 priority;
    i32 value;
} int_priority_item;

typedef struct {
    f64 priority;
    char name[32];
    i32 id;
} complex_item;

typedef struct {
    u8 priority;
    char data[256];
} large_item;

// Comparator functions
i32 min_heap_int_comp(const void* parent, const void* child) {
    i32 p_val = ((int_priority_item*)parent)->priority;
    i32 c_val = ((int_priority_item*)child)->priority;
    return p_val <= c_val;
}

i32 max_heap_int_comp(const void* parent, const void* child) {
    i32 p_val = ((int_priority_item*)parent)->priority;
    i32 c_val = ((int_priority_item*)child)->priority;
    return p_val >= c_val;
}

i32 min_heap_float_comp(const void* parent, const void* child) {
    f64 p_val = ((complex_item*)parent)->priority;
    f64 c_val = ((complex_item*)child)->priority;
    return p_val <= c_val;
}

i32 max_heap_float_comp(const void* parent, const void* child) {
    f64 p_val = ((complex_item*)parent)->priority;
    f64 c_val = ((complex_item*)child)->priority;
    return p_val >= c_val;
}

i32 min_heap_u8_comp(const void* parent, const void* child) {
    u8 p_val = ((large_item*)parent)->priority;
    u8 c_val = ((large_item*)child)->priority;
    return p_val <= c_val;
}

//  Basic functionality tests
bool test_priority_queue_create_destroy() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);
    EXPECTED_NOT_TO_BE(0, (u64)pq);
    EXPECTED_TO_BE(TRUE, priority_queue_empty(pq));
    EXPECTED_TO_BE(0, priority_queue_size(pq));
    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_single_element() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    int_priority_item item = {10, 100};
    priority_queue_push(pq, &item);

    EXPECTED_TO_BE(FALSE, priority_queue_empty(pq));
    EXPECTED_TO_BE(1, priority_queue_size(pq));

    int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
    EXPECTED_TO_BE(10, top->priority);
    EXPECTED_TO_BE(100, top->value);

    priority_queue_pop(pq);
    EXPECTED_TO_BE(TRUE, priority_queue_empty(pq));
    EXPECTED_TO_BE(0, priority_queue_size(pq));

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_min_heap_ordering() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    // Insert elements in random order
    int_priority_item items[] = {{50, 1}, {20, 2}, {80, 3}, {10, 4}, {30, 5}};
    for (u32 i = 0; i < 5; i++) {
        priority_queue_push(pq, &items[i]);
    }

    EXPECTED_TO_BE(5, priority_queue_size(pq));

    // Extract elements - should come out in ascending priority order
    i32 expected_priorities[] = {10, 20, 30, 50, 80};
    for (u32 i = 0; i < 5; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(expected_priorities[i], top->priority);
        priority_queue_pop(pq);
    }

    EXPECTED_TO_BE(TRUE, priority_queue_empty(pq));
    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_max_heap_ordering() {
    priority_queue* pq = priority_queue_create(int_priority_item, max_heap_int_comp);

    // Insert elements in random order
    int_priority_item items[] = {{50, 1}, {20, 2}, {80, 3}, {10, 4}, {30, 5}};
    for (u32 i = 0; i < 5; i++) {
        priority_queue_push(pq, &items[i]);
    }

    // Extract elements - should come out in descending priority order
    i32 expected_priorities[] = {80, 50, 30, 20, 10};
    for (u32 i = 0; i < 5; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(expected_priorities[i], top->priority);
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_duplicate_priorities() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    // Insert elements with duplicate priorities
    int_priority_item items[] = {{10, 1}, {10, 2}, {5, 3}, {10, 4}, {5, 5}};
    for (u32 i = 0; i < 5; i++) {
        priority_queue_push(pq, &items[i]);
    }

    // First two should have priority 5
    for (u32 i = 0; i < 2; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(5, top->priority);
        priority_queue_pop(pq);
    }

    // Next three should have priority 10
    for (u32 i = 0; i < 3; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(10, top->priority);
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_float_priorities() {
    priority_queue* pq = priority_queue_create(complex_item, min_heap_float_comp);

    complex_item items[] = {
        {3.14, "pi", 1},
        {2.71, "euler", 2},
        {1.41, "sqrt2", 3},
        {1.73, "sqrt3", 4}};

    for (u32 i = 0; i < 4; i++) {
        priority_queue_push(pq, &items[i]);
    }

    f64 expected_priorities[] = {1.41, 1.73, 2.71, 3.14};
    for (u32 i = 0; i < 4; i++) {
        complex_item* top = (complex_item*)priority_queue_top(pq);
        EXPECTED_FLOAT_TO_BE(expected_priorities[i], top->priority, 0.001);
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_large_struct_data() {
    priority_queue* pq = priority_queue_create(large_item, min_heap_u8_comp);

    large_item items[3];
    items[0].priority = 200;
    strcpy(items[0].data, "High priority item with lots of data");

    items[1].priority = 100;
    strcpy(items[1].data, "Medium priority item");

    items[2].priority = 50;
    strcpy(items[2].data, "Low priority item");

    for (u32 i = 0; i < 3; i++) {
        priority_queue_push(pq, &items[i]);
    }

    // Should come out in ascending priority order
    u8 expected_priorities[] = {50, 100, 200};
    const char* expected_data[] = {
        "Low priority item",
        "Medium priority item",
        "High priority item with lots of data"};

    for (u32 i = 0; i < 3; i++) {
        large_item* top = (large_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(expected_priorities[i], top->priority);
        EXPECTED_TO_BE(0, strcmp(expected_data[i], top->data));
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_sequential_insertion() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    // Insert in ascending order
    for (i32 i = 1; i <= 10; i++) {
        int_priority_item item = {i, i * 10};
        priority_queue_push(pq, &item);
    }

    // Should still maintain heap property
    for (i32 i = 1; i <= 10; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(i, top->priority);
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_reverse_sequential_insertion() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    // Insert in descending order
    for (i32 i = 10; i >= 1; i--) {
        int_priority_item item = {i, i * 10};
        priority_queue_push(pq, &item);
    }

    // Should still maintain heap property
    for (i32 i = 1; i <= 10; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(i, top->priority);
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_mixed_operations() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    // Mix push and pop operations
    int_priority_item item1 = {30, 1};
    priority_queue_push(pq, &item1);

    int_priority_item item2 = {10, 2};
    priority_queue_push(pq, &item2);

    // Pop the minimum (10)
    int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
    EXPECTED_TO_BE(10, top->priority);
    priority_queue_pop(pq);

    // Add more elements
    int_priority_item item3 = {5, 3};
    priority_queue_push(pq, &item3);

    int_priority_item item4 = {50, 4};
    priority_queue_push(pq, &item4);

    // Check remaining order: 5, 30, 50
    i32 expected[] = {5, 30, 50};
    for (u32 i = 0; i < 3; i++) {
        top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(expected[i], top->priority);
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_edge_case_single_pop() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    int_priority_item item = {42, 424};
    priority_queue_push(pq, &item);

    EXPECTED_TO_BE(1, priority_queue_size(pq));

    priority_queue_pop(pq);

    EXPECTED_TO_BE(0, priority_queue_size(pq));
    EXPECTED_TO_BE(TRUE, priority_queue_empty(pq));

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_stress_large_dataset() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    const u32 num_elements = 1000;

    // Insert elements in reverse order
    for (u32 i = num_elements; i > 0; i--) {
        int_priority_item item = {(i32)i, (i32)(i * 2)};
        priority_queue_push(pq, &item);
    }

    EXPECTED_TO_BE(num_elements, priority_queue_size(pq));

    // Extract all elements - should be in ascending order
    for (u32 i = 1; i <= num_elements; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE((i32)i, top->priority);
        priority_queue_pop(pq);
    }

    EXPECTED_TO_BE(TRUE, priority_queue_empty(pq));
    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_random_operations() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    random_seed(42); // Deterministic random for testing

    // Insert random elements
    i32 inserted[100];
    for (u32 i = 0; i < 100; i++) {
        inserted[i] = random() % 1000;
        int_priority_item item = {inserted[i], (i32)i};
        priority_queue_push(pq, &item);
    }

    // Extract all and verify heap property
    i32 last_priority = -1;
    for (u32 i = 0; i < 100; i++) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(TRUE, top->priority >= last_priority);
        last_priority = top->priority;
        priority_queue_pop(pq);
    }

    priority_queue_destroy(pq);
    return TRUE;
}

// Benchmark tests
bool benchmark_insertion() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    clock clk;
    clock_set(&clk);

    const u32 num_operations = 10000;
    random_seed(123);

    for (u32 i = 0; i < num_operations; i++) {
        int_priority_item item = {random() % 10000, (i32)i};
        priority_queue_push(pq, &item);
    }

    clock_update(&clk);
    PRINT_TIME("Benchmark insertion (10k elements)", clk.elapsed);

    priority_queue_destroy(pq);
    return TRUE;
}

bool benchmark_extraction() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    const u32 num_operations = 10000;
    random_seed(456);

    // Pre-populate the queue
    for (u32 i = 0; i < num_operations; i++) {
        int_priority_item item = {random() % 10000, (i32)i};
        priority_queue_push(pq, &item);
    }

    clock clk;
    clock_set(&clk);

    // Benchmark extraction
    while (!priority_queue_empty(pq)) {
        priority_queue_pop(pq);
    }

    clock_update(&clk);
    PRINT_TIME("Benchmark extraction (10k elements)", clk.elapsed);

    priority_queue_destroy(pq);
    return TRUE;
}

bool benchmark_mixed_operations() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    clock clk;
    clock_set(&clk);

    const u32 num_operations = 5000;
    random_seed(789);

    // Mixed operations: insert 2, extract 1, repeat
    for (u32 i = 0; i < num_operations; i++) {
        // Insert two elements
        int_priority_item item1 = {random() % 10000, (i32)(i * 2)};
        int_priority_item item2 = {random() % 10000, (i32)(i * 2 + 1)};
        priority_queue_push(pq, &item1);
        priority_queue_push(pq, &item2);

        // Extract one if queue is not empty
        if (!priority_queue_empty(pq)) {
            priority_queue_pop(pq);
        }
    }

    clock_update(&clk);
    PRINT_TIME("Benchmark mixed operations (15k ops)", clk.elapsed);

    priority_queue_destroy(pq);
    return TRUE;
}

bool test_priority_queue_heap_property_validation() {
    priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

    // Insert 50 random elements
    random_seed(999);
    for (u32 i = 0; i < 50; i++) {
        int_priority_item item = {random() % 100, (i32)i};
        priority_queue_push(pq, &item);
    }

    // Extract all elements and verify they come out in sorted order
    i32 last_priority = -1;
    u32 count = 0;
    while (!priority_queue_empty(pq)) {
        int_priority_item* top = (int_priority_item*)priority_queue_top(pq);
        EXPECTED_TO_BE(TRUE, top->priority >= last_priority);
        last_priority = top->priority;
        priority_queue_pop(pq);
        count++;
    }

    EXPECTED_TO_BE(50, count);
    priority_queue_destroy(pq);
    return TRUE;
}

// Performance comparison test
bool test_priority_queue_performance_comparison() {
    const u32 sizes[] = {100, 500, 1000, 5000};
    const u32 num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    for (u32 s = 0; s < num_sizes; s++) {
        u32 size = sizes[s];
        priority_queue* pq = priority_queue_create(int_priority_item, min_heap_int_comp);

        clock clk;
        random_seed(size);

        // Measure insertion time
        clock_set(&clk);
        for (u32 i = 0; i < size; i++) {
            int_priority_item item = {random() % (size * 2), (i32)i};
            priority_queue_push(pq, &item);
        }
        clock_update(&clk);

        PRINT_TIME("Insert %u elements", clk.elapsed);

        // Measure extraction time
        clock_set(&clk);
        while (!priority_queue_empty(pq)) {
            priority_queue_pop(pq);
        }
        clock_update(&clk);

        PRINT_TIME("Extract %u elements", clk.elapsed);

        priority_queue_destroy(pq);
    }

    return TRUE;
}

// Register all tests
void register_priority_queue_tests() {
    test_manager_add(test_priority_queue_create_destroy, "test_priority_queue_create_destroy");
    test_manager_add(test_priority_queue_single_element, "test_priority_queue_single_element");
    test_manager_add(test_priority_queue_min_heap_ordering, "test_priority_queue_min_heap_ordering");
    test_manager_add(test_priority_queue_max_heap_ordering, "test_priority_queue_max_heap_ordering");
    test_manager_add(test_priority_queue_duplicate_priorities, "test_priority_queue_duplicate_priorities");
    test_manager_add(test_priority_queue_float_priorities, "test_priority_queue_float_priorities");
    test_manager_add(test_priority_queue_large_struct_data, "test_priority_queue_large_struct_data");
    test_manager_add(test_priority_queue_sequential_insertion, "test_priority_queue_sequential_insertion");
    test_manager_add(test_priority_queue_reverse_sequential_insertion, "test_priority_queue_reverse_sequential_insertion");
    test_manager_add(test_priority_queue_mixed_operations, "test_priority_queue_mixed_operations");
    test_manager_add(test_priority_queue_edge_case_single_pop, "test_priority_queue_edge_case_single_pop");
    test_manager_add(test_priority_queue_stress_large_dataset, "test_priority_queue_stress_large_dataset");
    test_manager_add(test_priority_queue_random_operations, "test_priority_queue_random_operations");
    test_manager_add(test_priority_queue_heap_property_validation, "test_priority_queue_heap_property_validation");

    // Benchmark tests
    test_manager_add(benchmark_insertion, "benchmark_insertion");
    test_manager_add(benchmark_extraction, "benchmark_extraction");
    test_manager_add(benchmark_mixed_operations, "benchmark_mixed_operations");
    test_manager_add(test_priority_queue_performance_comparison, "test_priority_queue_performance_comparison");
}