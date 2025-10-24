#include "map.h"
#include "test_manager.h"
#include "zstring.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct point {
    f32 x, y;
} point;

typedef struct person {
    char name[32];
    u32 age;
    f64 salary;
} person;

typedef struct complex_key {
    u32 id;
    char category[16];
    bool active;
} complex_key;

// Comparison functions
int int_compare(const void* a, const void* b) {
    int ia = *(const int*)a;
    int ib = *(const int*)b;
    return (ia > ib) - (ia < ib);
}

int float_compare(const void* a, const void* b) {
    f32 fa = *(const f32*)a;
    f32 fb = *(const f32*)b;
    return (fa > fb) - (fa < fb);
}

int string_compare(const void* a, const void* b) {
    return strcmp((const char*)a, (const char*)b);
}

int point_compare(const void* a, const void* b) {
    const point* pa = (const point*)a;
    const point* pb = (const point*)b;
    f32 dist_a = pa->x * pa->x + pa->y * pa->y;
    f32 dist_b = pb->x * pb->x + pb->y * pb->y;
    return (dist_a > dist_b) - (dist_a < dist_b);
}

int complex_key_compare(const void* a, const void* b) {
    const complex_key* ca = (const complex_key*)a;
    const complex_key* cb = (const complex_key*)b;
    if (ca->id != cb->id)
        return (ca->id > cb->id) - (ca->id < cb->id);
    int str_cmp = strcmp(ca->category, cb->category);
    if (str_cmp != 0)
        return str_cmp;
    return (ca->active > cb->active) - (ca->active < cb->active);
}

// Basic functionality tests
bool test_map_map_creation_destruction() {
    map* mp = map_create(int, int, int_compare);
    EXPECTED_NOT_TO_BE(0, (u64)mp);
    EXPECTED_TO_BE(0, map_size(mp));
    map_destroy(mp);
    return TRUE;
}

bool test_map_single_insert_get() {
    map* mp = map_create(int, int, int_compare);

    map_insert_literal(mp, 42, 84);
    EXPECTED_TO_BE(1, map_size(mp));
    EXPECTED_TO_BE(TRUE, map_contains(mp, &(int){42}));

    int* value = (int*)map_get_value(mp, &(int){42});
    EXPECTED_TO_BE(84, *value);

    map_destroy(mp);
    return TRUE;
}

bool test_map_multiple_inserts() {
    map* mp = map_create(int, int, int_compare);

    for (int i = 0; i < 10; i++) {
        map_insert_literal(mp, i, i * 2);
    }

    EXPECTED_TO_BE(10, map_size(mp));

    for (int i = 0; i < 10; i++) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, &i));
        int* value = (int*)map_get_value(mp, &i);
        EXPECTED_TO_BE(i * 2, *value);
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_insert_duplicate_key() {
    map* mp = map_create(int, int, int_compare);

    map_insert_literal(mp, 10, 100);
    map_insert_literal(mp, 10, 200); // Should update value

    EXPECTED_TO_BE(1, map_size(mp));
    int* value = (int*)map_get_value(mp, &(int){10});
    EXPECTED_TO_BE(200, *value);

    map_destroy(mp);
    return TRUE;
}

bool test_map_remove_single() {
    map* mp = map_create(int, int, int_compare);

    map_insert_literal(mp, 42, 84);
    EXPECTED_TO_BE(1, map_size(mp));

    map_remove_literal(mp, 42);
    EXPECTED_TO_BE(0, map_size(mp));
    EXPECTED_TO_BE(FALSE, map_contains(mp, &(int){42}));

    map_destroy(mp);
    return TRUE;
}

bool test_map_remove_multiple() {
    map* mp = map_create(int, int, int_compare);

    for (int i = 0; i < 10; i++) {
        map_insert_literal(mp, i, i * 2);
    }

    // Remove even numbers
    for (int i = 0; i < 10; i += 2) {
        map_remove_literal(mp, i);
    }

    EXPECTED_TO_BE(5, map_size(mp));

    // Check remaining odd numbers
    for (int i = 1; i < 10; i += 2) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, &i));
    }

    // Check removed even numbers
    for (int i = 0; i < 10; i += 2) {
        EXPECTED_TO_BE(FALSE, map_contains(mp, &i));
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_clear() {
    map* mp = map_create(int, int, int_compare);

    for (int i = 0; i < 100; i++) {
        map_insert_literal(mp, i, i);
    }

    EXPECTED_TO_BE(100, map_size(mp));
    map_clear(mp);
    EXPECTED_TO_BE(0, map_size(mp));

    map_destroy(mp);
    return TRUE;
}

// Iterator tests
bool test_map_iterator_basic() {
    map* mp = map_create(int, int, int_compare);

    int keys[] = {5, 2, 8, 1, 3, 7, 9};
    int n = sizeof(keys) / sizeof(keys[0]);

    for (int i = 0; i < n; i++) {
        map_insert_literal(mp, keys[i], keys[i] * 10);
    }

    // Expected order: 1, 2, 3, 5, 7, 8, 9
    int expected[] = {1, 2, 3, 5, 7, 8, 9};
    int idx = 0;

    for (map_iterator* it = map_begin(mp); it != map_end(); it = map_next(mp, it)) {
        EXPECTED_TO_BE(expected[idx], *(int*)it->key);
        EXPECTED_TO_BE(expected[idx] * 10, *(int*)it->val);
        idx++;
    }

    EXPECTED_TO_BE(n, idx);

    map_destroy(mp);
    return TRUE;
}

bool test_map_iterator_empty_map() {
    map* mp = map_create(int, int, int_compare);

    map_iterator* it = map_begin(mp);
    EXPECTED_TO_BE((u64)map_end(), (u64)it);

    map_destroy(mp);
    return TRUE;
}

// Data type tests
bool test_map_float_keys() {
    map* mp = map_create(f32, int, float_compare);

    f32 keys[] = {3.14f, 2.71f, 1.41f, 1.73f};
    int n = sizeof(keys) / sizeof(keys[0]);

    for (int i = 0; i < n; i++) {
        map_insert(mp, &keys[i], &i);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    for (int i = 0; i < n; i++) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, &keys[i]));
        int* value = (int*)map_get_value(mp, &keys[i]);
        EXPECTED_TO_BE(i, *value);
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_string_keys() {
    map* mp = map_create(char[32], int, string_compare);

    char keys[][32] = {"apple", "banana", "cherry", "date"};
    int n = 4;

    for (int i = 0; i < n; i++) {
        map_insert(mp, keys[i], &i);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    for (int i = 0; i < n; i++) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, keys[i]));
        int* value = (int*)map_get_value(mp, keys[i]);
        EXPECTED_TO_BE(i, *value);
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_struct_keys() {
    map* mp = map_create(point, int, point_compare);

    point points[] = {{1.0f, 1.0f}, {2.0f, 0.0f}, {0.0f, 3.0f}, {1.5f, 1.5f}};
    int n = sizeof(points) / sizeof(points[0]);

    for (int i = 0; i < n; i++) {
        map_insert(mp, &points[i], &i);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    for (int i = 0; i < n; i++) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, &points[i]));
        int* value = (int*)map_get_value(mp, &points[i]);
        EXPECTED_TO_BE(i, *value);
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_struct_values() {
    map* mp = map_create(int, person, int_compare);

    person people[] = {
        {"Alice", 25, 50000.0},
        {"Bob", 30, 60000.0},
        {"Charlie", 35, 70000.0}};
    int n = sizeof(people) / sizeof(people[0]);

    for (int i = 0; i < n; i++) {
        map_insert(mp, &i, &people[i]);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    for (int i = 0; i < n; i++) {
        person* p = (person*)map_get_value(mp, &i);
        EXPECTED_TO_BE(0, strcmp(people[i].name, p->name));
        EXPECTED_TO_BE(people[i].age, p->age);
        EXPECTED_FLOAT_TO_BE(people[i].salary, p->salary, 0.001);
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_complex_struct_keys() {
    map* mp = map_create(complex_key, int, complex_key_compare);

    complex_key keys[] = {
        {1, "type_a", TRUE},
        {2, "type_b", FALSE},
        {1, "type_b", TRUE},
        {3, "type_a", FALSE}};
    int n = sizeof(keys) / sizeof(keys[0]);

    for (int i = 0; i < n; i++) {
        map_insert(mp, &keys[i], &i);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    for (int i = 0; i < n; i++) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, &keys[i]));
        int* value = (int*)map_get_value(mp, &keys[i]);
        EXPECTED_TO_BE(i, *value);
    }

    map_destroy(mp);
    return TRUE;
}

// Edge case tests
bool test_map_large_dataset() {
    map* mp = map_create(int, int, int_compare);
    const int n = 10000;

    // Insert in random order
    random_seed(42U);
    for (int i = 0; i < n; i++) {
        int key = random() % (n * 2);
        map_insert(mp, &key, &i);
    }

    EXPECTED_NOT_TO_BE(0, map_size(mp));

    // Test some random lookups
    for (int i = 0; i < 100; i++) {
        int key = random() % (n * 2);
        if (map_contains(mp, &key)) {
            int* value = (int*)map_get_value(mp, &key);
            EXPECTED_NOT_TO_BE(0, (u64)value);
        }
    }

    map_destroy(mp);
    return TRUE;
}

bool test_map_sequential_insert_remove() {
    map* mp = map_create(int, int, int_compare);
    const int n = 1000;

    // Sequential insert
    for (int i = 0; i < n; i++) {
        map_insert_literal(mp, i, i * 2);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    // Sequential remove
    for (int i = 0; i < n; i++) {
        map_remove_literal(mp, i);
        EXPECTED_TO_BE(n - i - 1, map_size(mp));
    }

    EXPECTED_TO_BE(0, map_size(mp));

    map_destroy(mp);
    return TRUE;
}

bool test_map_reverse_sequential_insert() {
    map* mp = map_create(int, int, int_compare);
    const int n = 1000;

    // Reverse sequential insert
    for (int i = n - 1; i >= 0; i--) {
        map_insert_literal(mp, i, i * 2);
    }

    EXPECTED_TO_BE(n, map_size(mp));

    // Verify all elements
    for (int i = 0; i < n; i++) {
        EXPECTED_TO_BE(TRUE, map_contains(mp, &i));
        int* value = (int*)map_get_value(mp, &i);
        EXPECTED_TO_BE(i * 2, *value);
    }

    map_destroy(mp);
    return TRUE;
}

// Performance map_benchmarks
bool map_benchmark_insert_performance() {
    map* mp = map_create(int, int, int_compare);
    const int n = 100000;
    clock clk;

    LOGI("Starting insert map_benchmark with %d elements", n);
    clock_set(&clk);

    for (int i = 0; i < n; i++) {
        map_insert_literal(mp, i, i);
    }

    clock_update(&clk);
    PRINT_TIME("Insert map_benchmark completed", clk.elapsed);
    LOGI("Average time per insert: %lf microseconds", (clk.elapsed * 1000000.0) / n);

    EXPECTED_TO_BE(n, map_size(mp));

    map_destroy(mp);
    return TRUE;
}

bool map_benchmark_lookup_performance() {
    map* mp = map_create(int, int, int_compare);
    const int n = 100000;
    const int lookups = 10000;
    clock clk;

    // Insert data
    for (int i = 0; i < n; i++) {
        map_insert_literal(mp, i, i * 2);
    }

    LOGI("Starting lookup map_benchmark with %d lookups", lookups);
    clock_set(&clk);

    random_seed(12345);
    for (int i = 0; i < lookups; i++) {
        int key = random() % n;
        int* value = (int*)map_get_value(mp, &key);
        (void)value; // Suppress unused warning
    }

    clock_update(&clk);
    PRINT_TIME("Lookup map_benchmark completed", clk.elapsed);
    LOGI("Average time per lookup: %lf microseconds", (clk.elapsed * 1000000.0) / lookups);

    map_destroy(mp);
    return TRUE;
}

bool map_benchmark_remove_performance() {
    map* mp = map_create(int, int, int_compare);
    const int n = 50000;
    clock clk;

    // Insert data
    for (int i = 0; i < n; i++) {
        map_insert_literal(mp, i, i);
    }

    LOGI("Starting remove map_benchmark with %d elements", n);
    clock_set(&clk);

    for (int i = 0; i < n; i++) {
        map_remove_literal(mp, i);
    }

    clock_update(&clk);
    PRINT_TIME("Remove map_benchmark completed", clk.elapsed);
    LOGI("Average time per remove: %lf microseconds", (clk.elapsed * 1000000.0) / n);

    EXPECTED_TO_BE(0, map_size(mp));

    map_destroy(mp);
    return TRUE;
}

bool map_benchmark_mixed_operations() {
    map* mp = map_create(int, int, int_compare);
    const int operations = 100000;
    clock clk;
    int insert_count = 0, remove_count = 0, lookup_count = 0;

    LOGI("Starting mixed operations map_benchmark with %d operations", operations);
    clock_set(&clk);

    random_seed(54321);
    for (int i = 0; i < operations; i++) {
        int op = random() % 10;
        int key = random() % 10000;

        if (op < 5) { // 50% inserts
            map_insert(mp, &key, &i);
            insert_count++;
        } else if (op < 8) { // 30% lookups
            if (map_contains(mp, &key)) {
                int* value = (int*)map_get_value(mp, &key);
                (void)value;
            }
            lookup_count++;
        } else { // 20% removes
            if (map_contains(mp, &key)) {
                map_remove(mp, &key);
                remove_count++;
            }
        }
    }

    clock_update(&clk);
    PRINT_TIME("Mixed operations map_benchmark completed", clk.elapsed);
    LOGI("Operations: %d inserts, %d lookups, %d removes", insert_count, lookup_count, remove_count);
    LOGI("Final map size: %llu", map_size(mp));

    map_destroy(mp);
    return TRUE;
}

// Memory stress tests
bool test_map_memory_stress() {
    const int iterations = 1000;
    const int elements_per_iteration = 1000;

    LOGI("Starting memory stress test: %d iterations of %d elements", iterations, elements_per_iteration);

    for (int iter = 0; iter < iterations; iter++) {
        map* mp = map_create(int, int, int_compare);

        // Fill map
        for (int i = 0; i < elements_per_iteration; i++) {
            map_insert_literal(mp, i, i * 2);
        }

        // Remove half
        for (int i = 0; i < elements_per_iteration / 2; i++) {
            map_remove_literal(mp, i);
        }

        // Add more
        for (int i = elements_per_iteration; i < elements_per_iteration + 100; i++) {
            map_insert_literal(mp, i, i * 2);
        }

        map_destroy(mp);

        if (iter % 100 == 0) {
            LOGI("Completed %d iterations", iter);
        }
    }

    LOGI("Memory stress test completed successfully");
    return TRUE;
}

// Red-black tree property tests
bool test_map_tree_balance() {
    map* mp = map_create(int, int, int_compare);
    const int n = 10000;

    // Insert sequential data (worst case for unbalanced tree)
    for (int i = 0; i < n; i++) {
        map_insert_literal(mp, i, i);
    }

    // If tree is balanced, operations should still be fast
    clock clk;
    clock_set(&clk);

    for (int i = 0; i < 1000; i++) {
        int key = i * 10;
        if (key < n) {
            int* value = (int*)map_get_value(mp, &key);
            EXPECTED_TO_BE(key, *value);
        }
    }

    clock_update(&clk);

    // Should complete quickly if balanced (< 0.1 seconds for 1000 lookups)
    EXPECTED_TO_BE(TRUE, clk.elapsed < 0.1);

    map_destroy(mp);
    return TRUE;
}

// Main test runner function
void register_map_tests() {

    // Basic functionality
    test_manager_add(test_map_map_creation_destruction, "test_map_map_creation_destruction");
    test_manager_add(test_map_single_insert_get, "test_map_single_insert_get");
    test_manager_add(test_map_multiple_inserts, "test_map_multiple_inserts");
    test_manager_add(test_map_insert_duplicate_key, "test_map_insert_duplicate_key");
    test_manager_add(test_map_remove_single, "test_map_remove_single");
    test_manager_add(test_map_remove_multiple, "Remove Multiple Elements");
    test_manager_add(test_map_clear, "Clear Map");

    // Iterator tests
    test_manager_add(test_map_iterator_basic, "Basic Iterator");
    test_manager_add(test_map_iterator_empty_map, "Iterator Empty Map");

    // Data type tests
    test_manager_add(test_map_float_keys, "Float Keys");
    test_manager_add(test_map_string_keys, "String Keys");
    test_manager_add(test_map_struct_keys, "Struct Keys");
    test_manager_add(test_map_struct_values, "Struct Values");
    test_manager_add(test_map_complex_struct_keys, "Complex Struct Keys");

    // Edge cases
    test_manager_add(test_map_large_dataset, "Large Dataset");
    test_manager_add(test_map_sequential_insert_remove, "Sequential Insert/Remove");
    test_manager_add(test_map_reverse_sequential_insert, "Reverse Sequential Insert");

    // Performance map_benchmarks
    test_manager_add(map_benchmark_insert_performance, "Insert Performance Benchmark");
    test_manager_add(map_benchmark_lookup_performance, "Lookup Performance Benchmark");
    test_manager_add(map_benchmark_remove_performance, "Remove Performance Benchmark");
    test_manager_add(map_benchmark_mixed_operations, "Mixed Operations Benchmark");

    // Stress tests
    test_manager_add(test_map_memory_stress, "Memory Stress Test");
    test_manager_add(test_map_tree_balance, "Tree Balance Test");
}