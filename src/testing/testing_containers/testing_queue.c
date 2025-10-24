#include "test_manager.h"
#include "queue.h"
#include "zstring.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct {
    i32 x, y, z;
} point3d;

typedef struct {
    char name[32];
    u32 id;
    f32 salary;
} employee;

typedef struct {
    u8 data[1024]; // Large struct for memory tests
} large_struct;

// Utility functions
static point3d create_point(i32 x, i32 y, i32 z) {
    point3d p = {x, y, z};
    return p;
}

static employee create_employee(const char* name, u32 id, f32 salary) {
    employee emp;
    strncpy(emp.name, name, sizeof(emp.name) - 1);
    emp.name[sizeof(emp.name) - 1] = '\0';
    emp.id = id;
    emp.salary = salary;
    return emp;
}

static bool points_equal(point3d* a, point3d* b) {
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

static bool employees_equal(employee* a, employee* b) {
    return strcmp(a->name, b->name) == 0 && a->id == b->id && a->salary == b->salary;
}

// Basic functionality tests
bool test_queue_create_destroy() {
    queue* q = queue_create(i32);
    EXPECTED_NOT_TO_BE(0, (u64)q);
    EXPECTED_TO_BE(0, queue_size(q));
    queue_destroy(q);
    return TRUE;
}

bool test_queue_push_single_element() {
    queue* q = queue_create(i32);
    i32 value = 42;

    queue_push(q, &value);
    EXPECTED_TO_BE(1, queue_size(q));

    i32* front = (i32*)queue_front(q);
    i32* back = (i32*)queue_back(q);
    EXPECTED_TO_BE(42, *front);
    EXPECTED_TO_BE(42, *back);

    queue_destroy(q);
    return TRUE;
}

bool test_queue_push_multiple_elements() {
    queue* q = queue_create(i32);
    i32 values[] = {1, 2, 3, 4, 5};

    for (u32 i = 0; i < 5; ++i) {
        queue_push(q, &values[i]);
    }

    EXPECTED_TO_BE(5, queue_size(q));

    i32* front = (i32*)queue_front(q);
    i32* back = (i32*)queue_back(q);
    EXPECTED_TO_BE(1, *front);
    EXPECTED_TO_BE(5, *back);

    queue_destroy(q);
    return TRUE;
}

bool test_queue_pop_single_element() {
    queue* q = queue_create(i32);
    i32 value = 100;

    queue_push(q, &value);
    queue_pop(q);

    EXPECTED_TO_BE(0, queue_size(q));

    queue_destroy(q);
    return TRUE;
}

bool test_queue_pop_multiple_elements() {
    queue* q = queue_create(i32);
    i32 values[] = {10, 20, 30};

    for (u32 i = 0; i < 3; ++i) {
        queue_push(q, &values[i]);
    }

    // Pop first element
    queue_pop(q);
    EXPECTED_TO_BE(2, queue_size(q));
    i32* front = (i32*)queue_front(q);
    EXPECTED_TO_BE(20, *front);

    // Pop second element
    queue_pop(q);
    EXPECTED_TO_BE(1, queue_size(q));
    front = (i32*)queue_front(q);
    EXPECTED_TO_BE(30, *front);

    queue_destroy(q);
    return TRUE;
}

bool test_queue_fifo_behavior() {
    queue* q = queue_create(i32);
    i32 values[] = {1, 2, 3, 4, 5};

    // Push all values
    for (u32 i = 0; i < 5; ++i) {
        queue_push(q, &values[i]);
    }

    // Pop and verify FIFO order
    for (u32 i = 0; i < 5; ++i) {
        i32* front = (i32*)queue_front(q);
        EXPECTED_TO_BE(values[i], *front);
        queue_pop(q);
    }

    EXPECTED_TO_BE(0, queue_size(q));
    queue_destroy(q);
    return TRUE;
}

// Data type tests
bool test_queue_with_floats() {
    queue* q = queue_create(f32);
    f32 values[] = {3.14f, 2.71f, 1.41f, 0.57f};

    for (u32 i = 0; i < 4; ++i) {
        queue_push(q, &values[i]);
    }

    EXPECTED_TO_BE(4, queue_size(q));

    for (u32 i = 0; i < 4; ++i) {
        f32* front = (f32*)queue_front(q);
        EXPECTED_FLOAT_TO_BE(values[i], *front, 0.001f);
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

bool test_queue_with_doubles() {
    queue* q = queue_create(f64);
    f64 values[] = {3.141592653589793, 2.718281828459045, 1.4142135623730951};

    for (u32 i = 0; i < 3; ++i) {
        queue_push(q, &values[i]);
    }

    for (u32 i = 0; i < 3; ++i) {
        f64* front = (f64*)queue_front(q);
        EXPECTED_FLOAT_TO_BE(values[i], *front, 0.000000001);
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

bool test_queue_with_structs() {
    queue* q = queue_create(point3d);
    point3d points[] = {
        create_point(1, 2, 3),
        create_point(4, 5, 6),
        create_point(7, 8, 9)};

    for (u32 i = 0; i < 3; ++i) {
        queue_push(q, &points[i]);
    }

    EXPECTED_TO_BE(3, queue_size(q));

    for (u32 i = 0; i < 3; ++i) {
        point3d* front = (point3d*)queue_front(q);
        if (!points_equal(front, &points[i])) {
            LOGE("Point mismatch at index %u", i);
            queue_destroy(q);
            return FALSE;
        }
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

bool test_queue_with_complex_structs() {
    queue* q = queue_create(employee);
    employee employees[] = {
        create_employee("Alice", 1001, 75000.0f),
        create_employee("Bob", 1002, 80000.0f),
        create_employee("Charlie", 1003, 85000.0f)};

    for (u32 i = 0; i < 3; ++i) {
        queue_push(q, &employees[i]);
    }

    for (u32 i = 0; i < 3; ++i) {
        employee* front = (employee*)queue_front(q);
        if (!employees_equal(front, &employees[i])) {
            LOGE("Employee mismatch at index %u", i);
            queue_destroy(q);
            return FALSE;
        }
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

bool test_queue_with_pointers() {
    queue* q = queue_create(i32*);
    i32 values[] = {100, 200, 300};
    i32* ptrs[] = {&values[0], &values[1], &values[2]};

    for (u32 i = 0; i < 3; ++i) {
        queue_push(q, &ptrs[i]);
    }

    for (u32 i = 0; i < 3; ++i) {
        i32** front = (i32**)queue_front(q);
        EXPECTED_TO_BE(values[i], **front);
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

// Edge cases and error conditions
bool test_queue_empty_operations() {
    queue* q = queue_create(i32);

    EXPECTED_TO_BE(0, queue_size(q));

    // Note: These operations should trigger assertions in debug builds
    // For testing purposes, we'll just verify the queue is empty

    queue_destroy(q);
    return TRUE;
}

// Memory and performance tests
bool test_queue_large_elements() {
    queue* q = queue_create(large_struct);

    for (u32 i = 0; i < 10; ++i) {
        large_struct ls;
        memset(&ls, i, sizeof(large_struct));
        queue_push(q, &ls);
    }

    EXPECTED_TO_BE(10, queue_size(q));

    for (u32 i = 0; i < 10; ++i) {
        large_struct* front = (large_struct*)queue_front(q);
        EXPECTED_TO_BE(i, front->data[0]);
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

bool test_queue_capacity_growth() {
    queue* q = queue_create(i32);

    // Push many elements to test vector growth
    for (u32 i = 0; i < 1000; ++i) {
        i32 value = i;
        queue_push(q, &value);
    }

    EXPECTED_TO_BE(1000, queue_size(q));

    // Verify all elements are correct
    for (u32 i = 0; i < 1000; ++i) {
        i32* front = (i32*)queue_front(q);
        EXPECTED_TO_BE(i, *front);
        queue_pop(q);
    }

    queue_destroy(q);
    return TRUE;
}

// Benchmark tests
bool benchmark_queue_push_performance() {
    const u32 NUM_OPERATIONS = 100000;
    queue* q = queue_create(i32);

    clock clk;
    clock_set(&clk);

    for (u32 i = 0; i < NUM_OPERATIONS; ++i) {
        i32 value = i;
        queue_push(q, &value);
    }

    clock_update(&clk);

    LOGD("Push %u elements: %lf seconds", NUM_OPERATIONS, clk.elapsed);
    EXPECTED_TO_BE(NUM_OPERATIONS, queue_size(q));

    queue_destroy(q);
    return TRUE;
}

bool benchmark_queue_pop_performance() {
    const u32 NUM_OPERATIONS = 100000;
    queue* q = queue_create(i32);

    // Fill queue
    for (u32 i = 0; i < NUM_OPERATIONS; ++i) {
        i32 value = i;
        queue_push(q, &value);
    }

    clock clk;
    clock_set(&clk);

    for (u32 i = 0; i < NUM_OPERATIONS; ++i) {
        queue_pop(q);
    }

    clock_update(&clk);

    LOGD("Pop %u elements: %lf seconds", NUM_OPERATIONS, clk.elapsed);
    EXPECTED_TO_BE(0, queue_size(q));

    queue_destroy(q);
    return TRUE;
}

bool benchmark_queue_mixed_operations() {
    const u32 NUM_OPERATIONS = 50000;
    queue* q = queue_create(i32);

    clock clk;
    clock_set(&clk);

    for (u32 i = 0; i < NUM_OPERATIONS; ++i) {
        // Push two elements
        i32 value1 = i * 2;
        i32 value2 = i * 2 + 1;
        queue_push(q, &value1);
        queue_push(q, &value2);

        // Pop one element
        queue_pop(q);
    }

    clock_update(&clk);

    LOGD("Mixed operations (%u): %lf seconds", NUM_OPERATIONS * 3, clk.elapsed);
    EXPECTED_TO_BE(NUM_OPERATIONS, queue_size(q));

    queue_destroy(q);
    return TRUE;
}

// Memory usage test
bool test_queue_memory_usage() {
    const u32 NUM_ELEMENTS = 10000;
    queue* q = queue_create(i32);

    // Fill queue
    for (u32 i = 0; i < NUM_ELEMENTS; ++i) {
        i32 value = i;
        queue_push(q, &value);
    }

    LOGD("Queue with %u elements created", NUM_ELEMENTS);

    // Empty queue
    while (queue_size(q) > 0) {
        queue_pop(q);
    }

    LOGD("Queue emptied");
    EXPECTED_TO_BE(0, queue_size(q));

    queue_destroy(q);
    return TRUE;
}

// Stress test
bool stress_test_queue() {
    const u32 NUM_CYCLES = 1000;
    const u32 ELEMENTS_PER_CYCLE = 100;

    queue* q = queue_create(i32);

    for (u32 cycle = 0; cycle < NUM_CYCLES; ++cycle) {
        // Fill queue
        for (u32 i = 0; i < ELEMENTS_PER_CYCLE; ++i) {
            i32 value = cycle * ELEMENTS_PER_CYCLE + i;
            queue_push(q, &value);
        }

        // Empty half the queue
        for (u32 i = 0; i < ELEMENTS_PER_CYCLE / 2; ++i) {
            queue_pop(q);
        }
    }

    u64 expected_size = NUM_CYCLES * ELEMENTS_PER_CYCLE / 2;
    EXPECTED_TO_BE(expected_size, queue_size(q));

    LOGD("Stress test completed: %u cycles, final size: %llu", NUM_CYCLES, queue_size(q));

    queue_destroy(q);
    return TRUE;
}

// Register all tests
void register_queue_tests() {
    // Basic functionality tests
    test_manager_add(test_queue_create_destroy, "queue_create_destroy");
    test_manager_add(test_queue_push_single_element, "queue_push_single_element");
    test_manager_add(test_queue_push_multiple_elements, "queue_push_multiple_elements");
    test_manager_add(test_queue_pop_single_element, "queue_pop_single_element");
    test_manager_add(test_queue_pop_multiple_elements, "queue_pop_multiple_elements");
    test_manager_add(test_queue_fifo_behavior, "queue_fifo_behavior");

    // Data type tests
    test_manager_add(test_queue_with_floats, "queue_with_floats");
    test_manager_add(test_queue_with_doubles, "queue_with_doubles");
    test_manager_add(test_queue_with_structs, "queue_with_structs");
    test_manager_add(test_queue_with_complex_structs, "queue_with_complex_structs");
    test_manager_add(test_queue_with_pointers, "queue_with_pointers");

    // Edge cases
    test_manager_add(test_queue_empty_operations, "queue_empty_operations");

    // Memory and performance tests
    test_manager_add(test_queue_large_elements, "queue_large_elements");
    test_manager_add(test_queue_capacity_growth, "queue_capacity_growth");

    // Benchmarks
    test_manager_add(benchmark_queue_push_performance, "benchmark_queue_push");
    test_manager_add(benchmark_queue_pop_performance, "benchmark_queue_pop");
    test_manager_add(benchmark_queue_mixed_operations, "benchmark_queue_mixed");

    // Stress tests
    test_manager_add(test_queue_memory_usage, "queue_memory_usage");
    test_manager_add(stress_test_queue, "stress_test_queue");
}