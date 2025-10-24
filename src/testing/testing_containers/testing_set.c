#include "test_manager.h"
#include "set.h"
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
    u32 age;
    f64 salary;
} person;

typedef struct {
    u64 id;
    char data[256];
} large_struct;

// Comparison functions
int set_int_compare(const void* a, const void* b) {
    i32 ia = *(const i32*)a;
    i32 ib = *(const i32*)b;
    return (ia > ib) - (ia < ib);
}

int set_float_compare(const void* a, const void* b) {
    f32 fa = *(const f32*)a;
    f32 fb = *(const f32*)b;
    return (fa > fb) - (fa < fb);
}

int set_string_compare(const void* a, const void* b) {
    return strcmp((const char*)a, (const char*)b);
}

int point3d_compare(const void* a, const void* b) {
    const point3d* pa = (const point3d*)a;
    const point3d* pb = (const point3d*)b;
    if (pa->x != pb->x)
        return (pa->x > pb->x) - (pa->x < pb->x);
    if (pa->y != pb->y)
        return (pa->y > pb->y) - (pa->y < pb->y);
    return (pa->z > pb->z) - (pa->z < pb->z);
}

int person_compare(const void* a, const void* b) {
    const person* pa = (const person*)a;
    const person* pb = (const person*)b;
    int name_cmp = strcmp(pa->name, pb->name);
    if (name_cmp != 0)
        return name_cmp;
    if (pa->age != pb->age)
        return (pa->age > pb->age) - (pa->age < pb->age);
    return (pa->salary > pb->salary) - (pa->salary < pb->salary);
}

int large_struct_compare(const void* a, const void* b) {
    const large_struct* la = (const large_struct*)a;
    const large_struct* lb = (const large_struct*)b;
    if (la->id != lb->id)
        return (la->id > lb->id) - (la->id < lb->id);
    return memcmp(la->data, lb->data, 256);
}

// Basic functionality tests
bool test_set_create_destroy() {
    set* st = set_create(i32, set_int_compare);
    EXPECTED_NOT_TO_BE(0, (u64)st);
    EXPECTED_TO_BE(0, set_size(st));
    set_destroy(st);
    return TRUE;
}

bool test_set_insert_single() {
    set* st = set_create(i32, set_int_compare);
    set_insert_literal(st, 42);
    EXPECTED_TO_BE(1, set_size(st));
    EXPECTED_TO_BE(TRUE, set_contains(st, &(i32){42}));
    set_destroy(st);
    return TRUE;
}

bool test_set_insert_multiple() {
    set* st = set_create(i32, set_int_compare);
    i32 values[] = {10, 5, 15, 3, 7, 12, 18};
    u64 count = sizeof(values) / sizeof(values[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, &values[i]);
    }

    EXPECTED_TO_BE(count, set_size(st));

    for (u64 i = 0; i < count; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, &values[i]));
    }

    set_destroy(st);
    return TRUE;
}

bool test_set_insert_duplicates() {
    set* st = set_create(i32, set_int_compare);
    set_insert_literal(st, 42);
    set_insert_literal(st, 42);
    set_insert_literal(st, 42);

    EXPECTED_TO_BE(1, set_size(st));
    EXPECTED_TO_BE(TRUE, set_contains(st, &(i32){42}));

    set_destroy(st);
    return TRUE;
}

bool test_set_remove_single() {
    set* st = set_create(i32, set_int_compare);
    set_insert_literal(st, 42);
    EXPECTED_TO_BE(1, set_size(st));

    set_remove_literal(st, 42);
    EXPECTED_TO_BE(0, set_size(st));
    EXPECTED_TO_BE(FALSE, set_contains(st, &(i32){42}));

    set_destroy(st);
    return TRUE;
}

bool test_set_remove_multiple() {
    set* st = set_create(i32, set_int_compare);
    i32 values[] = {10, 5, 15, 3, 7, 12, 18};
    u64 count = sizeof(values) / sizeof(values[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, &values[i]);
    }

    // Remove some values
    set_remove_literal(st, 5);
    set_remove_literal(st, 15);
    set_remove_literal(st, 3);

    EXPECTED_TO_BE(count - 3, set_size(st));
    EXPECTED_TO_BE(FALSE, set_contains(st, &(i32){5}));
    EXPECTED_TO_BE(FALSE, set_contains(st, &(i32){15}));
    EXPECTED_TO_BE(FALSE, set_contains(st, &(i32){3}));
    EXPECTED_TO_BE(TRUE, set_contains(st, &(i32){10}));
    EXPECTED_TO_BE(TRUE, set_contains(st, &(i32){7}));

    set_destroy(st);
    return TRUE;
}

bool test_set_clear() {
    set* st = set_create(i32, set_int_compare);
    for (i32 i = 0; i < 100; ++i) {
        set_insert(st, &i);
    }

    EXPECTED_TO_BE(100, set_size(st));
    set_clear(st);
    EXPECTED_TO_BE(0, set_size(st));

    set_destroy(st);
    return TRUE;
}

// Iterator tests
bool test_set_iterator_empty() {
    set* st = set_create(i32, set_int_compare);
    set_iterator* it = set_begin(st);
    EXPECTED_TO_BE((u64)set_end(), (u64)it);
    set_destroy(st);
    return TRUE;
}

bool test_set_iterator_single() {
    set* st = set_create(i32, set_int_compare);
    set_insert_literal(st, 42);

    set_iterator* it = set_begin(st);
    EXPECTED_NOT_TO_BE((u64)set_end(), (u64)it);
    EXPECTED_TO_BE(42, *(i32*)it->key);

    it = set_next(st, it);
    EXPECTED_TO_BE((u64)set_end(), (u64)it);

    set_destroy(st);
    return TRUE;
}

bool test_set_iterator_ordered() {
    set* st = set_create(i32, set_int_compare);
    i32 values[] = {10, 5, 15, 3, 7, 12, 18, 1, 6, 9, 11, 14, 16, 20};
    u64 count = sizeof(values) / sizeof(values[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, &values[i]);
    }

    // Verify iterator traverses in sorted order
    i32 prev = -1;
    u64 iter_count = 0;
    for (set_iterator* it = set_begin(st); it != set_end(); it = set_next(st, it)) {
        i32 current = *(i32*)it->key;
        EXPECTED_TO_BE(TRUE, current > prev);
        prev = current;
        iter_count++;
    }

    EXPECTED_TO_BE(count, iter_count);
    set_destroy(st);
    return TRUE;
}

// Data type specific tests
bool test_set_float() {
    set* st = set_create(f32, set_float_compare);
    f32 values[] = {3.14f, 2.71f, 1.41f, 1.73f, 0.57f};
    u64 count = sizeof(values) / sizeof(values[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, &values[i]);
    }

    EXPECTED_TO_BE(count, set_size(st));

    for (u64 i = 0; i < count; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, &values[i]));
    }

    set_destroy(st);
    return TRUE;
}

bool test_set_string() {
    set* st = set_create(char[32], set_string_compare);
    char strings[][32] = {"apple", "banana", "cherry", "date", "elderberry"};
    u64 count = sizeof(strings) / sizeof(strings[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, strings[i]);
    }

    EXPECTED_TO_BE(count, set_size(st));

    for (u64 i = 0; i < count; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, strings[i]));
    }

    set_destroy(st);
    return TRUE;
}

bool test_set_struct_point3d() {
    set* st = set_create(point3d, point3d_compare);
    point3d points[] = {{1, 2, 3}, {4, 5, 6}, {1, 2, 4}, {0, 0, 0}, {-1, -2, -3}};
    u64 count = sizeof(points) / sizeof(points[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, &points[i]);
    }

    EXPECTED_TO_BE(count, set_size(st));

    for (u64 i = 0; i < count; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, &points[i]));
    }

    set_destroy(st);
    return TRUE;
}

bool test_set_struct_person() {
    set* st = set_create(person, person_compare);
    person people[] = {
        {"Alice", 25, 50000.0},
        {"Bob", 30, 60000.0},
        {"Charlie", 35, 70000.0},
        {"Alice", 26, 55000.0}, // Different Alice
    };
    u64 count = sizeof(people) / sizeof(people[0]);

    for (u64 i = 0; i < count; ++i) {
        set_insert(st, &people[i]);
    }

    EXPECTED_TO_BE(count, set_size(st));

    for (u64 i = 0; i < count; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, &people[i]));
    }

    set_destroy(st);
    return TRUE;
}

bool test_set_large_struct() {
    set* st = set_create(large_struct, large_struct_compare);
    large_struct items[5];

    for (u64 i = 0; i < 5; ++i) {
        items[i].id = i;
        for (u64 j = 0; j < 256; ++j) {
            items[i].data[j] = (char)(i + j);
        }
        set_insert(st, &items[i]);
    }

    EXPECTED_TO_BE(5, set_size(st));

    for (u64 i = 0; i < 5; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, &items[i]));
    }

    set_destroy(st);
    return TRUE;
}

// Edge case tests
bool test_set_empty_operations() {
    set* st = set_create(i32, set_int_compare);

    EXPECTED_TO_BE(FALSE, set_contains(st, &(i32){42}));
    EXPECTED_TO_BE(0, set_size(st));
    EXPECTED_TO_BE((u64)set_end(), (u64)set_begin(st));

    set_clear(st); // Should not crash on empty set

    set_destroy(st);
    return TRUE;
}

bool test_set_single_element_operations() {
    set* st = set_create(i32, set_int_compare);
    set_insert_literal(st, 42);

    // Test all operations with single element
    EXPECTED_TO_BE(1, set_size(st));
    EXPECTED_TO_BE(TRUE, set_contains(st, &(i32){42}));
    EXPECTED_TO_BE(FALSE, set_contains(st, &(i32){43}));

    set_iterator* it = set_begin(st);
    EXPECTED_NOT_TO_BE((u64)set_end(), (u64)it);
    EXPECTED_TO_BE(42, *(i32*)it->key);

    it = set_next(st, it);
    EXPECTED_TO_BE((u64)set_end(), (u64)it);

    set_remove_literal(st, 42);
    EXPECTED_TO_BE(0, set_size(st));

    set_destroy(st);
    return TRUE;
}

bool test_set_sequential_insertion() {
    set* st = set_create(i32, set_int_compare);

    // Insert in ascending order (worst case for unbalanced BST)
    for (i32 i = 1; i <= 100; ++i) {
        set_insert(st, &i);
    }

    EXPECTED_TO_BE(100, set_size(st));

    // Verify all elements are present
    for (i32 i = 1; i <= 100; ++i) {
        EXPECTED_TO_BE(TRUE, set_contains(st, &i));
    }

    // Verify iterator order
    i32 expected = 1;
    for (set_iterator* it = set_begin(st); it != set_end(); it = set_next(st, it)) {
        EXPECTED_TO_BE(expected, *(i32*)it->key);
        expected++;
    }

    set_destroy(st);
    return TRUE;
}

bool test_set_reverse_sequential_insertion() {
    set* st = set_create(i32, set_int_compare);

    // Insert in descending order
    for (i32 i = 100; i >= 1; --i) {
        set_insert(st, &i);
    }

    EXPECTED_TO_BE(100, set_size(st));

    // Verify iterator still produces ascending order
    i32 expected = 1;
    for (set_iterator* it = set_begin(st); it != set_end(); it = set_next(st, it)) {
        EXPECTED_TO_BE(expected, *(i32*)it->key);
        expected++;
    }

    set_destroy(st);
    return TRUE;
}

// Performance benchmark tests
bool test_set_performance_insertion() {
    const u64 NUM_ELEMENTS = 10000;
    set* st = set_create(i32, set_int_compare);
    clock clk;

    random_seed(12345);

    clock_set(&clk);
    for (u64 i = 0; i < NUM_ELEMENTS; ++i) {
        i32 value = random() % (NUM_ELEMENTS * 10);
        set_insert(st, &value);
    }
    clock_update(&clk);

    LOGD("Insertion of %llu elements took %f seconds", NUM_ELEMENTS, clk.elapsed);
    EXPECTED_TO_BE(TRUE, clk.elapsed < 1.0); // Should complete in under 1 second

    set_destroy(st);
    return TRUE;
}

bool test_set_performance_lookup() {
    const u64 NUM_ELEMENTS = 10000;
    const u64 NUM_LOOKUPS = 50000;
    set* st = set_create(i32, set_int_compare);
    clock clk;

    random_seed(12345);

    // Insert elements
    for (u64 i = 0; i < NUM_ELEMENTS; ++i) {
        i32 value = random() % (NUM_ELEMENTS * 10);
        set_insert(st, &value);
    }

    // Benchmark lookups
    random_seed(54321);
    clock_set(&clk);
    u64 found_count = 0;
    for (u64 i = 0; i < NUM_LOOKUPS; ++i) {
        i32 value = random() % (NUM_ELEMENTS * 10);
        if (set_contains(st, &value)) {
            found_count++;
        }
    }
    clock_update(&clk);

    LOGD("Lookup of %llu elements took %f seconds (%llu found)",
         NUM_LOOKUPS, clk.elapsed, found_count);
    EXPECTED_TO_BE(TRUE, clk.elapsed < 0.1); // Should be very fast

    set_destroy(st);
    return TRUE;
}

bool test_set_performance_removal() {
    const u64 NUM_ELEMENTS = 5000;
    set* st = set_create(i32, set_int_compare);
    clock clk;

    // Insert elements first
    for (u64 i = 0; i < NUM_ELEMENTS; ++i) {
        set_insert(st, &(i32){i});
    }

    // Benchmark removal
    clock_set(&clk);
    for (u64 i = 0; i < NUM_ELEMENTS; i += 2) {
        set_remove(st, &(i32){i});
    }
    clock_update(&clk);

    LOGD("Removal of %llu elements took %f seconds", NUM_ELEMENTS / 2, clk.elapsed);
    EXPECTED_TO_BE(TRUE, clk.elapsed < 0.5);
    EXPECTED_TO_BE(NUM_ELEMENTS / 2, set_size(st));

    set_destroy(st);
    return TRUE;
}

bool test_set_performance_iteration() {
    const u64 NUM_ELEMENTS = 10000;
    set* st = set_create(i32, set_int_compare);
    clock clk;

    // Insert elements
    for (u64 i = 0; i < NUM_ELEMENTS; ++i) {
        set_insert(st, &(i32){i});
    }

    // Benchmark iteration
    clock_set(&clk);
    u64 count = 0;
    for (set_iterator* it = set_begin(st); it != set_end(); it = set_next(st, it)) {
        count++;
    }
    clock_update(&clk);

    LOGD("Iteration over %llu elements took %f seconds", NUM_ELEMENTS, clk.elapsed);
    EXPECTED_TO_BE(NUM_ELEMENTS, count);
    EXPECTED_TO_BE(TRUE, clk.elapsed < 0.1);

    set_destroy(st);
    return TRUE;
}

// Stress tests
bool test_set_stress_large_dataset() {
    const u64 NUM_ELEMENTS = 50000;
    set* st = set_create(u64, set_int_compare);
    clock clk;

    clock_set(&clk);

    random_seed(98765);

    u64 vals[NUM_ELEMENTS] = {0};
    // Mixed operations
    for (u64 i = 0; i < NUM_ELEMENTS; ++i) {
        u64 value = random() % (NUM_ELEMENTS);

        if (i % 3 == 0) {
            vals[value] = value;
            set_insert(st, &value);
        } else if (i % 3 == 1) {
            set_contains(st, &vals[value]);
        } else {
            if (vals[value])
                set_remove(st, &value);
            vals[value] = 0;
        }
    }

    clock_update(&clk);

    LOGD("Stress test with %llu mixed operations took %f seconds",
         NUM_ELEMENTS, clk.elapsed);
    LOGD("Final set size: %llu", set_size(st));

    EXPECTED_TO_BE(TRUE, clk.elapsed < 5.0);

    set_destroy(st);
    return TRUE;
}

// Memory leak test (basic check)
bool test_set_memory_operations() {
    const u64 NUM_ITERATIONS = 1000;

    for (u64 iter = 0; iter < NUM_ITERATIONS; ++iter) {
        set* st = set_create(i32, set_int_compare);

        // Insert some elements
        for (i32 i = 0; i < 10; ++i) {
            set_insert(st, &i);
        }

        // Remove some elements
        for (i32 i = 0; i < 5; ++i) {
            set_remove(st, &i);
        }

        // Clear and destroy
        set_clear(st);
        set_destroy(st);
    }

    return TRUE;
}

// Main test registration function
void register_set_tests() {
    // Basic functionality
    test_manager_add(test_set_create_destroy, "set_create_destroy");
    test_manager_add(test_set_insert_single, "set_insert_single");
    test_manager_add(test_set_insert_multiple, "set_insert_multiple");
    test_manager_add(test_set_insert_duplicates, "set_insert_duplicates");
    test_manager_add(test_set_remove_single, "set_remove_single");
    test_manager_add(test_set_remove_multiple, "set_remove_multiple");
    test_manager_add(test_set_clear, "set_clear");

    // Iterator tests
    test_manager_add(test_set_iterator_empty, "set_iterator_empty");
    test_manager_add(test_set_iterator_single, "set_iterator_single");
    test_manager_add(test_set_iterator_ordered, "set_iterator_ordered");

    // Data type tests
    test_manager_add(test_set_float, "set_float");
    test_manager_add(test_set_string, "set_string");
    test_manager_add(test_set_struct_point3d, "set_struct_point3d");
    test_manager_add(test_set_struct_person, "set_struct_person");
    test_manager_add(test_set_large_struct, "set_large_struct");

    // Edge cases
    test_manager_add(test_set_empty_operations, "set_empty_operations");
    test_manager_add(test_set_single_element_operations, "set_single_element_operations");
    test_manager_add(test_set_sequential_insertion, "set_sequential_insertion");
    test_manager_add(test_set_reverse_sequential_insertion, "set_reverse_sequential_insertion");

    // Performance benchmarks
    test_manager_add(test_set_performance_insertion, "set_performance_insertion");
    test_manager_add(test_set_performance_lookup, "set_performance_lookup");
    test_manager_add(test_set_performance_removal, "set_performance_removal");
    test_manager_add(test_set_performance_iteration, "set_performance_iteration");

    // Stress tests
    test_manager_add(test_set_stress_large_dataset, "set_stress_large_dataset");
    test_manager_add(test_set_memory_operations, "set_memory_operations");
}