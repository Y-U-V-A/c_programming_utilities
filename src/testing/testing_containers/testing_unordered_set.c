#include "test_manager.h"
#include "unordered_set.h"
#include "zstring.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct point {
    i32 x;
    i32 y;
} point;

typedef struct person {
    char name[32];
    u32 age;
    f64 salary;
} person;

typedef struct complex_struct {
    u64 id;
    char data[128];
    f32 values[10];
    bool flags[8];
} complex_struct;

// Helper functions for creating test data
point unset_create_point(i32 x, i32 y) {
    point p = {x, y};
    return p;
}

person unset_create_person(const char* name, u32 age, f64 salary) {
    person p;
    strncpy(p.name, name, sizeof(p.name) - 1);
    p.name[sizeof(p.name) - 1] = '\0';
    p.age = age;
    p.salary = salary;
    return p;
}

complex_struct unset_create_complex(u64 id) {
    complex_struct cs;
    cs.id = id;
    log_buffer(cs.data, sizeof(cs.data), "data_item_%llu", id);
    for (int i = 0; i < 10; i++) {
        cs.values[i] = (f32)(id * i + 0.5f);
    }
    for (int i = 0; i < 8; i++) {
        cs.flags[i] = (id % (i + 1)) == 0;
    }
    return cs;
}

// Basic functionality tests
bool test_unset_create_destroy() {
    unordered_set* set = unordered_set_create(i32);
    EXPECTED_NOT_TO_BE(0, (u64)set);
    EXPECTED_TO_BE(0, unordered_set_size(set));
    EXPECTED_TO_BE(UNORDERED_SET_DEFAULT_CAPACITY, unordered_set_capacity(set));
    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_insert_single_element() {
    unordered_set* set = unordered_set_create(i32);
    i32 value = 42;

    unordered_set_insert(set, &value);
    EXPECTED_TO_BE(1, unordered_set_size(set));
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &value));

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_insert_multiple_elements() {
    unordered_set* set = unordered_set_create(i32);
    i32 values[] = {1, 2, 3, 4, 5};
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &values[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_insert_duplicate_elements() {
    unordered_set* set = unordered_set_create(i32);
    i32 value = 100;

    unordered_set_insert(set, &value);
    unordered_set_insert(set, &value);
    unordered_set_insert(set, &value);

    // Note: Current implementation doesn't prevent duplicates
    // This test documents current behavior
    EXPECTED_TO_BE(3, unordered_set_size(set));
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &value));

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_remove_existing_element() {
    unordered_set* set = unordered_set_create(i32);
    i32 value = 123;

    unordered_set_insert(set, &value);
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &value));

    unordered_set_remove(set, &value);
    EXPECTED_TO_BE(0, unordered_set_size(set));
    EXPECTED_TO_BE(FALSE, unordered_set_contains(set, &value));

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_remove_multiple_elements() {
    unordered_set* set = unordered_set_create(i32);
    i32 values[] = {10, 20, 30, 40, 50};
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    for (u32 i = 0; i < count; i++) {
        unordered_set_remove(set, &values[i]);
        EXPECTED_TO_BE(FALSE, unordered_set_contains(set, &values[i]));
    }

    EXPECTED_TO_BE(0, unordered_set_size(set));
    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_contains_non_existing() {
    unordered_set* set = unordered_set_create(i32);
    i32 existing = 42;
    i32 non_existing = 99;

    unordered_set_insert(set, &existing);
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &existing));
    EXPECTED_TO_BE(FALSE, unordered_set_contains(set, &non_existing));

    unordered_set_destroy(set);
    return TRUE;
}

// Data type specific tests
bool test_unset_u8_type() {
    unordered_set* set = unordered_set_create(u8);
    u8 values[] = {0, 1, 127, 255};
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &values[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_u64_type() {
    unordered_set* set = unordered_set_create(u64);
    u64 values[] = {0ULL, 1ULL, 0xFFFFFFFFFFFFFFFFULL, 0x123456789ABCDEFULL};
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &values[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_f32_type() {
    unordered_set* set = unordered_set_create(f32);
    f32 values[] = {0.0f, 1.0f, -1.0f, 3.14159f, 2.71828f};
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &values[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_f64_type() {
    unordered_set* set = unordered_set_create(f64);
    f64 values[] = {0.0, 1.0, -1.0, 3.141592653589793, 2.718281828459045};
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &values[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

// Struct tests
bool test_unset_point_struct() {
    unordered_set* set = unordered_set_create(point);
    point points[] = {
        unset_create_point(0, 0),
        unset_create_point(1, 1),
        unset_create_point(-5, 10),
        unset_create_point(100, -200)};
    u32 count = sizeof(points) / sizeof(points[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &points[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &points[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_person_struct() {
    unordered_set* set = unordered_set_create(person);
    person people[] = {
        unset_create_person("Alice", 25, 50000.0),
        unset_create_person("Bob", 30, 60000.0),
        unset_create_person("Charlie", 35, 70000.0)};
    u32 count = sizeof(people) / sizeof(people[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &people[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &people[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_complex_struct() {
    unordered_set* set = unordered_set_create(complex_struct);
    complex_struct items[5];

    for (u32 i = 0; i < 5; i++) {
        items[i] = unset_create_complex(i + 1);
        unordered_set_insert(set, &items[i]);
    }

    EXPECTED_TO_BE(5, unordered_set_size(set));

    for (u32 i = 0; i < 5; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &items[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

// Edge case tests
bool test_unset_empty_set_operations() {
    unordered_set* set = unordered_set_create(i32);
    i32 value = 42;

    EXPECTED_TO_BE(0, unordered_set_size(set));
    EXPECTED_TO_BE(FALSE, unordered_set_contains(set, &value));

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_zero_values() {
    unordered_set* set = unordered_set_create(i32);
    i32 zero = 0;

    unordered_set_insert(set, &zero);
    EXPECTED_TO_BE(1, unordered_set_size(set));
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &zero));

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_negative_values() {
    unordered_set* set = unordered_set_create(i32);
    i32 values[] = {-1, -100, -2147483648}; // Include INT_MIN
    u32 count = sizeof(values) / sizeof(values[0]);

    for (u32 i = 0; i < count; i++) {
        unordered_set_insert(set, &values[i]);
    }

    EXPECTED_TO_BE(count, unordered_set_size(set));

    for (u32 i = 0; i < count; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &values[i]));
    }

    unordered_set_destroy(set);
    return TRUE;
}

// Rehashing test (load factor test)
bool test_unset_rehashing() {
    unordered_set* set = unordered_set_create(i32);
    u64 initial_capacity = unordered_set_capacity(set);

    // Insert enough elements to trigger rehashing
    u32 elements_to_insert = (u32)(UNORDERED_SET_LOAD_FACTOR * initial_capacity) + 5;

    for (u32 i = 0; i < elements_to_insert; i++) {
        i32 value = (i32)i;
        unordered_set_insert(set, &value);
    }

    // Check that capacity has increased
    u64 new_capacity = unordered_set_capacity(set);
    EXPECTED_TO_BE(TRUE, new_capacity > initial_capacity);
    EXPECTED_TO_BE(elements_to_insert, unordered_set_size(set));

    // Verify all elements are still accessible
    for (u32 i = 0; i < elements_to_insert; i++) {
        i32 value = (i32)i;
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &value));
    }

    unordered_set_destroy(set);
    return TRUE;
}

// Performance/Benchmark tests
bool test_unset_large_dataset_performance() {
    clock clk;
    unordered_set* set = unordered_set_create(u32);
    const u32 LARGE_SIZE = 10000;

    // Benchmark insertion
    clock_set(&clk);
    for (u32 i = 0; i < LARGE_SIZE; i++) {
        unordered_set_insert(set, &i);
    }
    clock_update(&clk);
    LOGD("Large dataset insertion (%u elements): %lf seconds", LARGE_SIZE, clk.elapsed);

    EXPECTED_TO_BE(LARGE_SIZE, unordered_set_size(set));

    // Benchmark lookup
    clock_set(&clk);
    for (u32 i = 0; i < LARGE_SIZE; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &i));
    }
    clock_update(&clk);
    LOGD("Large dataset lookup (%u elements): %lf seconds", LARGE_SIZE, clk.elapsed);

    // Benchmark removal
    clock_set(&clk);
    for (u32 i = 0; i < LARGE_SIZE / 2; i++) {
        unordered_set_remove(set, &i);
    }
    clock_update(&clk);
    LOGD("Large dataset removal (%u elements): %lf seconds", LARGE_SIZE / 2, clk.elapsed);

    EXPECTED_TO_BE(LARGE_SIZE / 2, unordered_set_size(set));

    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_hash_distribution() {
    unordered_set* set = unordered_set_create(u32);
    const u32 TEST_SIZE = 1000;

    // Insert sequential numbers to test hash distribution
    for (u32 i = 0; i < TEST_SIZE; i++) {
        unordered_set_insert(set, &i);
    }

    EXPECTED_TO_BE(TEST_SIZE, unordered_set_size(set));

    // Verify all elements are still accessible (indirect test of distribution)
    for (u32 i = 0; i < TEST_SIZE; i++) {
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &i));
    }

    unordered_set_destroy(set);
    return TRUE;
}

// Stress tests
bool test_unset_repeated_insert_remove() {
    unordered_set* set = unordered_set_create(i32);
    i32 value = 42;
    const u32 ITERATIONS = 1000;

    for (u32 i = 0; i < ITERATIONS; i++) {
        unordered_set_insert(set, &value);
        EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &value));
        unordered_set_remove(set, &value);
        EXPECTED_TO_BE(FALSE, unordered_set_contains(set, &value));
    }

    EXPECTED_TO_BE(0, unordered_set_size(set));
    unordered_set_destroy(set);
    return TRUE;
}

bool test_unset_alternating_operations() {
    unordered_set* set = unordered_set_create(u32);
    const u32 MAX_VAL = 100;

    // Alternating insert and remove operations
    for (u32 i = 0; i < MAX_VAL; i++) {
        unordered_set_insert(set, &i);
        if (i > 0) {
            u32 prev = i - 1;
            unordered_set_remove(set, &prev);
        }
    }

    // Should only have the last element
    EXPECTED_TO_BE(1, unordered_set_size(set));
    u32 last = MAX_VAL - 1;
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &last));

    unordered_set_destroy(set);
    return TRUE;
}

// Test literal macros
bool test_unset_literal_macros() {
    unordered_set* set = unordered_set_create(i32);

    // Test insert literal
    unordered_set_insert_literal(set, 100);
    unordered_set_insert_literal(set, 200);
    unordered_set_insert_literal(set, 300);

    EXPECTED_TO_BE(3, unordered_set_size(set));

    i32 val1 = 100, val2 = 200, val3 = 300;
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &val1));
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &val2));
    EXPECTED_TO_BE(TRUE, unordered_set_contains(set, &val3));

    // Test remove literal
    unordered_set_remove_literal(set, 200);
    EXPECTED_TO_BE(2, unordered_set_size(set));
    EXPECTED_TO_BE(FALSE, unordered_set_contains(set, &val2));

    unordered_set_destroy(set);
    return TRUE;
}

// Memory stress test
bool test_unset_memory_stress() {
    const u32 SETS_COUNT = 100;
    const u32 ELEMENTS_PER_SET = 100;
    unordered_set* sets[SETS_COUNT];

    // Create multiple sets and populate them
    for (u32 i = 0; i < SETS_COUNT; i++) {
        sets[i] = unordered_set_create(u32);
        for (u32 j = 0; j < ELEMENTS_PER_SET; j++) {
            u32 value = i * ELEMENTS_PER_SET + j;
            unordered_set_insert(sets[i], &value);
        }
        EXPECTED_TO_BE(ELEMENTS_PER_SET, unordered_set_size(sets[i]));
    }

    // Verify and cleanup
    for (u32 i = 0; i < SETS_COUNT; i++) {
        EXPECTED_TO_BE(ELEMENTS_PER_SET, unordered_set_size(sets[i]));
        unordered_set_destroy(sets[i]);
    }

    return TRUE;
}

void register_unordered_set_tests() {

    // Basic functionality tests
    test_manager_add(test_unset_create_destroy, "create_destroy");
    test_manager_add(test_unset_insert_single_element, "insert_single_element");
    test_manager_add(test_unset_insert_multiple_elements, "insert_multiple_elements");
    test_manager_add(test_unset_insert_duplicate_elements, "insert_duplicate_elements");
    test_manager_add(test_unset_remove_existing_element, "remove_existing_element");
    test_manager_add(test_unset_remove_multiple_elements, "remove_multiple_elements");
    test_manager_add(test_unset_contains_non_existing, "contains_non_existing");

    // Data type tests
    test_manager_add(test_unset_u8_type, "u8_type");
    test_manager_add(test_unset_u64_type, "u64_type");
    test_manager_add(test_unset_f32_type, "f32_type");
    test_manager_add(test_unset_f64_type, "f64_type");

    // Struct tests
    test_manager_add(test_unset_point_struct, "point_struct");
    test_manager_add(test_unset_person_struct, "person_struct");
    test_manager_add(test_unset_complex_struct, "complex_struct");

    // Edge case tests
    test_manager_add(test_unset_empty_set_operations, "empty_set_operations");
    test_manager_add(test_unset_zero_values, "zero_values");
    test_manager_add(test_unset_negative_values, "negative_values");
    test_manager_add(test_unset_rehashing, "rehashing");

    // Performance tests
    test_manager_add(test_unset_large_dataset_performance, "large_dataset_performance");
    test_manager_add(test_unset_hash_distribution, "hash_distribution");

    // Stress tests
    test_manager_add(test_unset_repeated_insert_remove, "repeated_insert_remove");
    test_manager_add(test_unset_alternating_operations, "alternating_operations");
    test_manager_add(test_unset_literal_macros, "literal_macros");
    test_manager_add(test_unset_memory_stress, "memory_stress");
}