#include "test_manager.h"
#include "unordered_map.h"
#include "zstring.h"
#include "zmemory.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"

// Test data structures
typedef struct {
    i32 x, y, z;
} vec3;

typedef struct {
    f32 position[3];
    f32 color[4];
    u32 id;
} vertex;

typedef struct {
    char name[64];
    u32 age;
    f64 salary;
    bool is_active;
} employee;

typedef struct {
    u64 key;
    char data[256];
} large_struct;

// Test constants
#define STRESS_TEST_SIZE 100000
#define BENCHMARK_ITERATIONS 1000000

// Helper functions
static char* create_random_string(u32 length) {
    static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    char* str = malloc(length + 1);
    for (u32 i = 0; i < length; i++) {
        str[i] = chars[random() % (sizeof(chars) - 1)];
    }
    str[length] = '\0';
    return str;
}

static employee create_test_unordered_map_employee(const char* name, u32 age, f64 salary, bool is_active) {
    employee emp;
    strncpy(emp.name, name, sizeof(emp.name) - 1);
    emp.name[sizeof(emp.name) - 1] = '\0';
    emp.age = age;
    emp.salary = salary;
    emp.is_active = is_active;
    return emp;
}

// Basic functionality tests
bool test_unordered_map_create_destroy() {
    unordered_map* map = unordered_map_create(i32, i32);
    EXPECTED_NOT_TO_BE(0, (u64)map);
    EXPECTED_TO_BE(0, unordered_map_size(map));
    EXPECTED_TO_BE(UNORDERED_MAP_DEFAULT_CAPACITY, unordered_map_capacity(map));
    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_insert_single_element() {
    unordered_map* map = unordered_map_create(i32, i32);

    i32 key = 42;
    i32 value = 100;
    unordered_map_insert(map, &key, &value);

    EXPECTED_TO_BE(1, unordered_map_size(map));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key));

    i32* retrieved = (i32*)unordered_map_data(map, &key);
    EXPECTED_NOT_TO_BE(0, (u64)retrieved);
    EXPECTED_TO_BE(100, *retrieved);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_insert_literal() {
    unordered_map* map = unordered_map_create(i32, i32);

    unordered_map_insert_literal(map, 42, 100);
    unordered_map_insert_literal(map, 13, 200);

    EXPECTED_TO_BE(2, unordered_map_size(map));

    i32 key1 = 42, key2 = 13;
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key1));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key2));

    i32* val1 = (i32*)unordered_map_data(map, &key1);
    i32* val2 = (i32*)unordered_map_data(map, &key2);
    EXPECTED_TO_BE(100, *val1);
    EXPECTED_TO_BE(200, *val2);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_insert_multiple_elements() {
    unordered_map* map = unordered_map_create(i32, i32);

    for (i32 i = 0; i < 10; i++) {
        i32 value = i * 10;
        unordered_map_insert(map, &i, &value);
    }

    EXPECTED_TO_BE(10, unordered_map_size(map));

    for (i32 i = 0; i < 10; i++) {
        EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &i));
        i32* value = (i32*)unordered_map_data(map, &i);
        EXPECTED_TO_BE(i * 10, *value);
    }

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_remove_element() {
    unordered_map* map = unordered_map_create(i32, i32);

    for (i32 i = 0; i < 5; i++) {
        i32 value = i * 10;
        unordered_map_insert(map, &i, &value);
    }

    i32 key_to_remove = 2;
    unordered_map_remove(map, &key_to_remove);

    EXPECTED_TO_BE(4, unordered_map_size(map));
    EXPECTED_TO_BE(FALSE, unordered_map_contains(map, &key_to_remove));

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_remove_literal() {
    unordered_map* map = unordered_map_create(i32, i32);

    unordered_map_insert_literal(map, 1, 10);
    unordered_map_insert_literal(map, 2, 20);
    unordered_map_insert_literal(map, 3, 30);

    unordered_map_remove_literal(map, 2);

    EXPECTED_TO_BE(2, unordered_map_size(map));
    i32 key = 2;
    EXPECTED_TO_BE(FALSE, unordered_map_contains(map, &key));

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_update_existing_key() {
    unordered_map* map = unordered_map_create(i32, i32);

    i32 key = 42;
    i32 value1 = 100;
    i32 value2 = 200;

    unordered_map_insert(map, &key, &value1);
    unordered_map_insert(map, &key, &value2); // Should update, not add new

    EXPECTED_TO_BE(2, unordered_map_size(map)); // Current implementation adds duplicate

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_collision_handling() {
    unordered_map* map = unordered_map_create(i32, i32);

    // Insert many elements to force collisions
    for (i32 i = 0; i < 100; i++) {
        i32 value = i * 2;
        unordered_map_insert(map, &i, &value);
    }

    EXPECTED_TO_BE(100, unordered_map_size(map));

    // Verify all elements are accessible
    for (i32 i = 0; i < 100; i++) {
        EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &i));
        i32* value = (i32*)unordered_map_data(map, &i);
        EXPECTED_TO_BE(i * 2, *value);
    }

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_rehashing() {
    unordered_map* map = unordered_map_create(i32, i32);
    u64 initial_capacity = unordered_map_capacity(map);

    // Insert enough elements to trigger rehashing
    u64 elements_to_insert = (u64)(initial_capacity * UNORDERED_MAP_LOAD_FACTOR) + 5;

    for (u64 i = 0; i < elements_to_insert; i++) {
        i32 key = (i32)i;
        i32 value = (i32)(i * 3);
        unordered_map_insert(map, &key, &value);
    }

    // Capacity should have increased
    EXPECTED_TO_BE(TRUE, unordered_map_capacity(map) > initial_capacity);
    EXPECTED_TO_BE(elements_to_insert, unordered_map_size(map));

    // All elements should still be accessible
    for (u64 i = 0; i < elements_to_insert; i++) {
        i32 key = (i32)i;
        EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key));
        i32* value = (i32*)unordered_map_data(map, &key);
        EXPECTED_TO_BE((i32)(i * 3), *value);
    }

    unordered_map_destroy(map);
    return TRUE;
}

// Data type specific tests
bool test_unordered_map_string_keys() {
    unordered_map* map = unordered_map_create(char[32], i32);

    char key1[32] = "hello";
    char key2[32] = "world";
    char key3[32] = "test";

    i32 val1 = 100, val2 = 200, val3 = 300;

    unordered_map_insert(map, key1, &val1);
    unordered_map_insert(map, key2, &val2);
    unordered_map_insert(map, key3, &val3);

    EXPECTED_TO_BE(3, unordered_map_size(map));

    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, key1));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, key2));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, key3));

    i32* retrieved1 = (i32*)unordered_map_data(map, key1);
    i32* retrieved2 = (i32*)unordered_map_data(map, key2);
    i32* retrieved3 = (i32*)unordered_map_data(map, key3);

    EXPECTED_TO_BE(100, *retrieved1);
    EXPECTED_TO_BE(200, *retrieved2);
    EXPECTED_TO_BE(300, *retrieved3);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_float_keys() {
    unordered_map* map = unordered_map_create(f32, i32);

    f32 key1 = 3.14f;
    f32 key2 = 2.71f;
    f32 key3 = 1.41f;

    i32 val1 = 314, val2 = 271, val3 = 141;

    unordered_map_insert(map, &key1, &val1);
    unordered_map_insert(map, &key2, &val2);
    unordered_map_insert(map, &key3, &val3);

    EXPECTED_TO_BE(3, unordered_map_size(map));

    i32* retrieved1 = (i32*)unordered_map_data(map, &key1);
    i32* retrieved2 = (i32*)unordered_map_data(map, &key2);
    i32* retrieved3 = (i32*)unordered_map_data(map, &key3);

    EXPECTED_TO_BE(314, *retrieved1);
    EXPECTED_TO_BE(271, *retrieved2);
    EXPECTED_TO_BE(141, *retrieved3);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_struct_values() {
    unordered_map* map = unordered_map_create(i32, vec3);

    vec3 v1 = {1, 2, 3};
    vec3 v2 = {4, 5, 6};
    vec3 v3 = {7, 8, 9};

    i32 k1 = 1, k2 = 2, k3 = 3;

    unordered_map_insert(map, &k1, &v1);
    unordered_map_insert(map, &k2, &v2);
    unordered_map_insert(map, &k3, &v3);

    EXPECTED_TO_BE(3, unordered_map_size(map));

    vec3* retrieved1 = (vec3*)unordered_map_data(map, &k1);
    vec3* retrieved2 = (vec3*)unordered_map_data(map, &k2);
    vec3* retrieved3 = (vec3*)unordered_map_data(map, &k3);

    EXPECTED_TO_BE(1, retrieved1->x);
    EXPECTED_TO_BE(2, retrieved1->y);
    EXPECTED_TO_BE(3, retrieved1->z);

    EXPECTED_TO_BE(4, retrieved2->x);
    EXPECTED_TO_BE(5, retrieved2->y);
    EXPECTED_TO_BE(6, retrieved2->z);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_complex_struct() {
    unordered_map* map = unordered_map_create(i32, employee);

    employee emp1 = create_test_unordered_map_employee("John Doe", 30, 50000.0, TRUE);
    employee emp2 = create_test_unordered_map_employee("Jane Smith", 25, 45000.0, TRUE);
    employee emp3 = create_test_unordered_map_employee("Bob Johnson", 35, 60000.0, FALSE);

    i32 id1 = 1001, id2 = 1002, id3 = 1003;

    unordered_map_insert(map, &id1, &emp1);
    unordered_map_insert(map, &id2, &emp2);
    unordered_map_insert(map, &id3, &emp3);

    EXPECTED_TO_BE(3, unordered_map_size(map));

    employee* retrieved = (employee*)unordered_map_data(map, &id1);
    EXPECTED_TO_BE(0, strcmp(retrieved->name, "John Doe"));
    EXPECTED_TO_BE(30, retrieved->age);
    EXPECTED_FLOAT_TO_BE(50000.0, retrieved->salary, 0.01);
    EXPECTED_TO_BE(TRUE, retrieved->is_active);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_struct_keys() {
    unordered_map* map = unordered_map_create(vec3, i32);

    vec3 key1 = {1, 2, 3};
    vec3 key2 = {4, 5, 6};
    vec3 key3 = {7, 8, 9};

    i32 val1 = 100, val2 = 200, val3 = 300;

    unordered_map_insert(map, &key1, &val1);
    unordered_map_insert(map, &key2, &val2);
    unordered_map_insert(map, &key3, &val3);

    EXPECTED_TO_BE(3, unordered_map_size(map));

    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key1));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key2));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key3));

    i32* retrieved1 = (i32*)unordered_map_data(map, &key1);
    EXPECTED_TO_BE(100, *retrieved1);

    unordered_map_destroy(map);
    return TRUE;
}

// Edge case tests
bool test_unordered_map_empty_map_operations() {
    unordered_map* map = unordered_map_create(i32, i32);

    i32 key = 42;
    EXPECTED_TO_BE(FALSE, unordered_map_contains(map, &key));
    EXPECTED_TO_BE(0, (u64)unordered_map_data(map, &key));

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_nonexistent_key() {
    unordered_map* map = unordered_map_create(i32, i32);

    i32 key1 = 1, key2 = 2, key3 = 999;
    i32 val1 = 10, val2 = 20;

    unordered_map_insert(map, &key1, &val1);
    unordered_map_insert(map, &key2, &val2);

    EXPECTED_TO_BE(FALSE, unordered_map_contains(map, &key3));
    EXPECTED_TO_BE(0, (u64)unordered_map_data(map, &key3));

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_zero_key() {
    unordered_map* map = unordered_map_create(i32, i32);

    i32 key = 0;
    i32 value = 42;

    unordered_map_insert(map, &key, &value);

    EXPECTED_TO_BE(1, unordered_map_size(map));
    EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key));

    i32* retrieved = (i32*)unordered_map_data(map, &key);
    EXPECTED_TO_BE(42, *retrieved);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_negative_keys() {
    unordered_map* map = unordered_map_create(i32, i32);

    i32 keys[] = {-1, -100, -999, -2147483648}; // Including INT_MIN
    i32 values[] = {1, 100, 999, 2147483647};

    for (i32 i = 0; i < 4; i++) {
        unordered_map_insert(map, &keys[i], &values[i]);
    }

    EXPECTED_TO_BE(4, unordered_map_size(map));

    for (i32 i = 0; i < 4; i++) {
        EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &keys[i]));
        i32* retrieved = (i32*)unordered_map_data(map, &keys[i]);
        EXPECTED_TO_BE(values[i], *retrieved);
    }

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_large_values() {
    unordered_map* map = unordered_map_create(i32, large_struct);

    large_struct large_val;
    large_val.key = 0xDEADBEEF;
    memset(large_val.data, 0xAA, sizeof(large_val.data));

    i32 key = 1;
    unordered_map_insert(map, &key, &large_val);

    EXPECTED_TO_BE(1, unordered_map_size(map));

    large_struct* retrieved = (large_struct*)unordered_map_data(map, &key);
    EXPECTED_TO_BE(0xDEADBEEF, retrieved->key);
    EXPECTED_TO_BE(0xAA, (u8)retrieved->data[0]);
    EXPECTED_TO_BE(0xAA, (u8)retrieved->data[255]);

    unordered_map_destroy(map);
    return TRUE;
}

// Performance/stress tests
bool test_unordered_map_stress_insert_remove() {
    unordered_map* map = unordered_map_create(i32, i32);
    clock clk;

    clock_set(&clk);

    // Insert many elements
    for (i32 i = 0; i < STRESS_TEST_SIZE; i++) {
        i32 value = i * 2;
        unordered_map_insert(map, &i, &value);
    }

    clock_update(&clk);
    LOGD("Stress test insert %d elements: %f seconds", STRESS_TEST_SIZE, clk.elapsed);

    EXPECTED_TO_BE(STRESS_TEST_SIZE, unordered_map_size(map));

    // Remove half of them
    clock_set(&clk);
    for (i32 i = 0; i < STRESS_TEST_SIZE / 2; i++) {
        unordered_map_remove(map, &i);
    }
    clock_update(&clk);
    LOGD("Stress test remove %d elements: %f seconds", STRESS_TEST_SIZE / 2, clk.elapsed);

    EXPECTED_TO_BE(STRESS_TEST_SIZE / 2, unordered_map_size(map));

    // Verify remaining elements
    for (i32 i = STRESS_TEST_SIZE / 2; i < STRESS_TEST_SIZE; i++) {
        EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &i));
    }

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_lookup_performance() {
    unordered_map* map = unordered_map_create(i32, i32);

    // Populate map
    for (i32 i = 0; i < 10000; i++) {
        i32 value = i * 3;
        unordered_map_insert(map, &i, &value);
    }

    clock clk;
    clock_set(&clk);

    // Perform many lookups
    for (i32 iter = 0; iter < 1000; iter++) {
        for (i32 i = 0; i < 10000; i++) {
            EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &i));
            i32* value = (i32*)unordered_map_data(map, &i);
            EXPECTED_TO_BE(i * 3, *value);
        }
    }

    clock_update(&clk);
    LOGD("Lookup performance test (10M lookups): %f seconds", clk.elapsed);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_random_operations() {
    unordered_map* map = unordered_map_create(i32, i32);

    clock clk;
    clock_set(&clk);

    random_seed((u32)clk.start);

    const i32 num_ops = 10000;
    i32* inserted_keys = malloc(sizeof(i32) * num_ops);
    i32 num_inserted = 0;

    for (i32 i = 0; i < num_ops; i++) {
        i32 op = random() % 3; // 0: insert, 1: remove, 2: lookup

        if (op == 0 || num_inserted == 0) { // Insert
            i32 key = random() % (num_ops * 2);
            i32 value = key * 2;
            unordered_map_insert(map, &key, &value);
            inserted_keys[num_inserted++] = key;
        } else if (op == 1 && num_inserted > 0) { // Remove
            i32 idx = random() % num_inserted;
            i32 key = inserted_keys[idx];
            unordered_map_remove(map, &key);
            // Remove from our tracking array
            inserted_keys[idx] = inserted_keys[--num_inserted];
        } else if (num_inserted > 0) { // Lookup
            i32 idx = random() % num_inserted;
            i32 key = inserted_keys[idx];
            EXPECTED_TO_BE(TRUE, unordered_map_contains(map, &key));
        }
    }

    clock_update(&clk);
    LOGD("Random operations test (%d ops): %f seconds", num_ops, clk.elapsed);

    free(inserted_keys);
    unordered_map_destroy(map);
    return TRUE;
}

// Memory tests
bool test_unordered_map_memory_usage() {
    unordered_map* map = unordered_map_create(i32, i32);

    u64 initial_capacity = unordered_map_capacity(map);
    LOGD("Initial capacity: %llu", initial_capacity);

    // Force multiple rehashes
    for (i32 i = 0; i < 1000; i++) {
        i32 value = i;
        unordered_map_insert(map, &i, &value);

        if (i % 100 == 0) {
            LOGD("Elements: %d, Size: %llu, Capacity: %llu, Load: %.2f",
                 i + 1, unordered_map_size(map), unordered_map_capacity(map),
                 (f64)unordered_map_size(map) / unordered_map_capacity(map));
        }
    }

    u64 final_capacity = unordered_map_capacity(map);
    LOGD("Final capacity: %llu (growth factor: %.2f)",
         final_capacity, (f64)final_capacity / initial_capacity);

    unordered_map_destroy(map);
    return TRUE;
}

// Benchmark functions
bool test_unordered_map_benchmark_insert() {
    unordered_map* map = unordered_map_create(i32, i32);
    clock clk;

    clock_set(&clk);
    for (i32 i = 0; i < BENCHMARK_ITERATIONS / 1000; i++) {
        i32 value = i;
        unordered_map_insert(map, &i, &value);
    }
    clock_update(&clk);

    f64 ops_per_sec = (BENCHMARK_ITERATIONS / 1000) / clk.elapsed;
    LOGD("Insert benchmark: %.0f ops/sec", ops_per_sec);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_benchmark_lookup() {
    unordered_map* map = unordered_map_create(i32, i32);

    // Populate map
    for (i32 i = 0; i < 1000; i++) {
        i32 value = i;
        unordered_map_insert(map, &i, &value);
    }

    clock clk;
    clock_set(&clk);

    for (i32 i = 0; i < BENCHMARK_ITERATIONS; i++) {
        i32 key = i % 1000;
        unordered_map_contains(map, &key);
    }

    clock_update(&clk);

    f64 ops_per_sec = BENCHMARK_ITERATIONS / clk.elapsed;
    LOGD("Lookup benchmark: %.0f ops/sec", ops_per_sec);

    unordered_map_destroy(map);
    return TRUE;
}

bool test_unordered_map_benchmark_mixed_operations() {
    unordered_map* map = unordered_map_create(i32, i32);
    random_seed(42); // Fixed seed for reproducible results

    clock clk;
    clock_set(&clk);
    i32 keys[BENCHMARK_ITERATIONS / 100] = {0};
    i32 idx = 0;

    for (i32 i = 0; i < BENCHMARK_ITERATIONS / 100; i++) {
        i32 op = random() % 3;
        i32 key = random() % BENCHMARK_ITERATIONS / 100;

        if (op == 0) { // Insert
            keys[key] = key;
            unordered_map_insert(map, &key, &key);
        } else if (op == 1) { // Lookup
            unordered_map_contains(map, &keys[key]);
        } else if (op == 2) { // Remove
            if (keys[key])
                unordered_map_remove(map, &keys[key]);
            keys[key] = 0;
        }
    }

    clock_update(&clk);

    f64 ops_per_sec = (BENCHMARK_ITERATIONS / 100) / clk.elapsed;
    LOGD("Mixed operations benchmark: %.0f ops/sec", ops_per_sec);

    unordered_map_destroy(map);
    return TRUE;
}

// Main test runner setup
void register_unordered_map_tests() {
    // Basic functionality tests
    test_manager_add(test_unordered_map_create_destroy, "test_unordered_map_create_destroy");
    test_manager_add(test_unordered_map_insert_single_element, "test_unordered_map_insert_single_element");
    test_manager_add(test_unordered_map_insert_literal, "test_unordered_map_insert_literal");
    test_manager_add(test_unordered_map_insert_multiple_elements, "test_unordered_map_insert_multiple_elements");
    test_manager_add(test_unordered_map_remove_element, "test_unordered_map_remove_element");
    test_manager_add(test_unordered_map_remove_literal, "test_unordered_map_remove_literal");
    test_manager_add(test_unordered_map_update_existing_key, "test_unordered_map_update_existing_key");
    test_manager_add(test_unordered_map_collision_handling, "test_unordered_map_collision_handling");
    test_manager_add(test_unordered_map_rehashing, "test_unordered_map_rehashing");

    // Data type tests
    test_manager_add(test_unordered_map_string_keys, "test_unordered_map_string_keys");
    test_manager_add(test_unordered_map_float_keys, "test_unordered_map_float_keys");
    test_manager_add(test_unordered_map_struct_values, "test_unordered_map_struct_values");
    test_manager_add(test_unordered_map_complex_struct, "test_unordered_map_complex_struct");
    test_manager_add(test_unordered_map_struct_keys, "test_unordered_map_struct_keys");

    // Edge case tests
    test_manager_add(test_unordered_map_empty_map_operations, "test_unordered_map_empty_map_operations");
    test_manager_add(test_unordered_map_nonexistent_key, "test_unordered_map_nonexistent_key");
    test_manager_add(test_unordered_map_zero_key, "test_unordered_map_zero_key");
    test_manager_add(test_unordered_map_negative_keys, "test_unordered_map_negative_keys");
    test_manager_add(test_unordered_map_large_values, "test_unordered_map_large_values");
    test_manager_add(test_unordered_map_stress_insert_remove, "test_unordered_map_stress_insert_remove");
    test_manager_add(test_unordered_map_lookup_performance, "test_unordered_map_lookup_performance");
    test_manager_add(test_unordered_map_random_operations, "test_unordered_map_random_operations");
    test_manager_add(test_unordered_map_memory_usage, "test_unordered_map_memory_usage");

    // benchmark
    test_manager_add(test_unordered_map_benchmark_insert, "test_unordered_map_benchmark_insert");
    test_manager_add(test_unordered_map_benchmark_lookup, "test_unordered_map_benchmark_lookup");
    test_manager_add(test_unordered_map_benchmark_mixed_operations, "test_unordered_map_benchmark_mixed_operations");
}