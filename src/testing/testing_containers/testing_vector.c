#include "test_manager.h"
#include "vector.h"
#include "zstring.h"
#include "logger.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct point {
    f32 x, y, z;
} point;

typedef struct person {
    char name[32];
    u32 age;
    f64 height;
} person;

typedef struct complex_struct {
    u64 id;
    char buffer[64];
    point position;
    f32 values[4];
} complex_struct;

// Helper functions for creating test data
point create_point(f32 x, f32 y, f32 z) {
    point p = {x, y, z};
    return p;
}

person create_person(const char* name, u32 age, f64 height) {
    person p;
    strncpy(p.name, name, sizeof(p.name) - 1);
    p.name[sizeof(p.name) - 1] = '\0';
    p.age = age;
    p.height = height;
    return p;
}

complex_struct create_complex(u64 id, const char* text, point pos) {
    complex_struct cs;
    cs.id = id;
    strncpy(cs.buffer, text, sizeof(cs.buffer) - 1);
    cs.buffer[sizeof(cs.buffer) - 1] = '\0';
    cs.position = pos;
    cs.values[0] = 1.0f;
    cs.values[1] = 2.0f;
    cs.values[2] = 3.0f;
    cs.values[3] = 4.0f;
    return cs;
}

// Basic functionality tests
bool test_vector_create_destroy() {
    void* vec = vector_create(i32);
    EXPECTED_NOT_TO_BE(0, (u64)vec);
    EXPECTED_TO_BE(0, vector_size(vec));
    EXPECTED_TO_BE(VECTOR_DEFAULT_CAPACITY, vector_capacity(vec));
    EXPECTED_TO_BE(sizeof(i32), vector_stride(vec));
    vector_destroy(vec);
    return TRUE;
}

bool test_vector_reserve() {
    void* vec = vector_reserve(f64, 100);
    EXPECTED_NOT_TO_BE(0, (u64)vec);
    EXPECTED_TO_BE(100, vector_size(vec));
    EXPECTED_TO_BE(100, vector_capacity(vec));
    EXPECTED_TO_BE(sizeof(f64), vector_stride(vec));
    vector_destroy(vec);
    return TRUE;
}

bool test_vector_push_back_integers() {
    void* vec = vector_create(i32);

    for (i32 i = 0; i < 10; ++i) {
        vector_push_back_literal(vec, i);
    }

    EXPECTED_TO_BE(10, vector_size(vec));

    i32* data = (i32*)vec;
    for (i32 i = 0; i < 10; ++i) {
        EXPECTED_TO_BE(i, data[i]);
    }

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_push_back_floats() {
    void* vec = vector_create(f32);

    for (f32 i = 0.5f; i < 5.0f; i += 0.5f) {
        vector_push_back_literal(vec, i);
    }

    EXPECTED_TO_BE(9, vector_size(vec));

    f32* data = (f32*)vec;
    f32 expected = 0.5f;
    for (u64 i = 0; i < 9; ++i) {
        EXPECTED_FLOAT_TO_BE(expected, data[i], 0.001f);
        expected += 0.5f;
    }

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_push_back_structs() {
    void* vec = vector_create(point);

    point p1 = create_point(1.0f, 2.0f, 3.0f);
    point p2 = create_point(4.0f, 5.0f, 6.0f);
    point p3 = create_point(7.0f, 8.0f, 9.0f);

    vector_push_back(vec, &p1);
    vector_push_back(vec, &p2);
    vector_push_back(vec, &p3);

    EXPECTED_TO_BE(3, vector_size(vec));

    point* data = (point*)vec;
    EXPECTED_FLOAT_TO_BE(1.0f, data[0].x, 0.001f);
    EXPECTED_FLOAT_TO_BE(2.0f, data[0].y, 0.001f);
    EXPECTED_FLOAT_TO_BE(3.0f, data[0].z, 0.001f);

    EXPECTED_FLOAT_TO_BE(4.0f, data[1].x, 0.001f);
    EXPECTED_FLOAT_TO_BE(5.0f, data[1].y, 0.001f);
    EXPECTED_FLOAT_TO_BE(6.0f, data[1].z, 0.001f);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_pop_back() {
    void* vec = vector_create(i32);

    for (i32 i = 0; i < 5; ++i) {
        vector_push_back_literal(vec, i);
    }

    EXPECTED_TO_BE(5, vector_size(vec));

    vector_pop_back(vec);
    EXPECTED_TO_BE(4, vector_size(vec));

    vector_pop_back(vec);
    EXPECTED_TO_BE(3, vector_size(vec));

    i32* data = (i32*)vec;
    EXPECTED_TO_BE(0, data[0]);
    EXPECTED_TO_BE(1, data[1]);
    EXPECTED_TO_BE(2, data[2]);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_insert() {
    void* vec = vector_create(i32);

    // Insert at beginning
    vector_insert_literal(vec, 0, 10);
    vector_insert_literal(vec, 0, 20);
    vector_insert_literal(vec, 0, 30);

    EXPECTED_TO_BE(3, vector_size(vec));

    i32* data = (i32*)vec;
    EXPECTED_TO_BE(30, data[0]);
    EXPECTED_TO_BE(20, data[1]);
    EXPECTED_TO_BE(10, data[2]);

    // Insert in middle
    vector_insert_literal(vec, 1, 25);
    EXPECTED_TO_BE(4, vector_size(vec));
    EXPECTED_TO_BE(30, data[0]);
    EXPECTED_TO_BE(25, data[1]);
    EXPECTED_TO_BE(20, data[2]);
    EXPECTED_TO_BE(10, data[3]);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_remove() {
    void* vec = vector_create(i32);

    for (i32 i = 0; i < 5; ++i) {
        vector_push_back_literal(vec, i);
    }

    // Remove from middle
    vector_remove(vec, 2);
    EXPECTED_TO_BE(4, vector_size(vec));

    i32* data = (i32*)vec;
    EXPECTED_TO_BE(0, data[0]);
    EXPECTED_TO_BE(1, data[1]);
    EXPECTED_TO_BE(3, data[2]);
    EXPECTED_TO_BE(4, data[3]);

    // Remove from beginning
    vector_remove(vec, 0);
    EXPECTED_TO_BE(3, vector_size(vec));
    EXPECTED_TO_BE(1, data[0]);
    EXPECTED_TO_BE(3, data[1]);
    EXPECTED_TO_BE(4, data[2]);

    // Remove from end
    vector_remove(vec, 2);
    EXPECTED_TO_BE(2, vector_size(vec));
    EXPECTED_TO_BE(1, data[0]);
    EXPECTED_TO_BE(3, data[1]);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_resize() {
    void* vec = vector_create(i32);

    // Resize to larger size
    vector_resize(vec, 100);
    EXPECTED_TO_BE(100, vector_size(vec));
    EXPECTED_TO_BE(100, vector_capacity(vec));

    // Fill some data
    i32* data = (i32*)vec;
    for (i32 i = 0; i < 100; ++i) {
        data[i] = i;
    }

    // Resize to smaller size
    vector_resize(vec, 50);
    EXPECTED_TO_BE(50, vector_size(vec));

    // Verify data integrity
    for (i32 i = 0; i < 50; ++i) {
        EXPECTED_TO_BE(i, data[i]);
    }

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_shrink_to_fit() {
    void* vec = vector_create(i32);

    // Resize to large capacity
    vector_resize(vec, 1000);
    EXPECTED_TO_BE(1000, vector_capacity(vec));

    // Resize down
    vector_resize(vec, 10);
    EXPECTED_TO_BE(10, vector_size(vec));
    EXPECTED_TO_BE(1000, vector_capacity(vec)); // Capacity shouldn't change

    // Shrink to fit
    vector_shrink_to_fit(vec);
    EXPECTED_TO_BE(10, vector_size(vec));
    EXPECTED_TO_BE(10, vector_capacity(vec));

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_clear() {
    void* vec = vector_create(i32);

    for (i32 i = 0; i < 10; ++i) {
        vector_push_back_literal(vec, i);
    }

    EXPECTED_TO_BE(10, vector_size(vec));

    vector_clear(vec);
    EXPECTED_TO_BE(0, vector_size(vec));

    // Capacity should remain unchanged
    EXPECTED_TO_BE(16, vector_capacity(vec)); // Should be grown from 4->8->16

    vector_destroy(vec);
    return TRUE;
}

// Advanced struct tests
bool test_vector_complex_structs() {
    void* vec = vector_create(person);

    person p1 = create_person("Alice", 25, 5.6);
    person p2 = create_person("Bob", 30, 6.1);
    person p3 = create_person("Charlie", 35, 5.9);

    vector_push_back(vec, &p1);
    vector_push_back(vec, &p2);
    vector_push_back(vec, &p3);

    EXPECTED_TO_BE(3, vector_size(vec));

    person* data = (person*)vec;
    EXPECTED_TO_BE(0, strcmp(data[0].name, "Alice"));
    EXPECTED_TO_BE(25, data[0].age);
    EXPECTED_FLOAT_TO_BE(5.6, data[0].height, 0.001);

    EXPECTED_TO_BE(0, strcmp(data[1].name, "Bob"));
    EXPECTED_TO_BE(30, data[1].age);
    EXPECTED_FLOAT_TO_BE(6.1, data[1].height, 0.001);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_nested_structs() {
    void* vec = vector_create(complex_struct);

    point pos = create_point(10.0f, 20.0f, 30.0f);
    complex_struct cs1 = create_complex(1, "Test1", pos);

    pos = create_point(40.0f, 50.0f, 60.0f);
    complex_struct cs2 = create_complex(2, "Test2", pos);

    vector_push_back(vec, &cs1);
    vector_push_back(vec, &cs2);

    EXPECTED_TO_BE(2, vector_size(vec));

    complex_struct* data = (complex_struct*)vec;
    EXPECTED_TO_BE(1, data[0].id);
    EXPECTED_TO_BE(0, strcmp(data[0].buffer, "Test1"));
    EXPECTED_FLOAT_TO_BE(10.0f, data[0].position.x, 0.001f);
    EXPECTED_FLOAT_TO_BE(20.0f, data[0].position.y, 0.001f);
    EXPECTED_FLOAT_TO_BE(30.0f, data[0].position.z, 0.001f);

    EXPECTED_TO_BE(2, data[1].id);
    EXPECTED_TO_BE(0, strcmp(data[1].buffer, "Test2"));
    EXPECTED_FLOAT_TO_BE(40.0f, data[1].position.x, 0.001f);

    vector_destroy(vec);
    return TRUE;
}

// Edge case tests
bool test_vector_empty_operations() {
    void* vec = vector_create(i32);

    EXPECTED_TO_BE(0, vector_size(vec));

    // These should be safe on empty vector
    vector_clear(vec);
    EXPECTED_TO_BE(0, vector_size(vec));

    vector_resize(vec, 0);
    EXPECTED_TO_BE(0, vector_size(vec));

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_capacity_growth() {
    void* vec = vector_create(i32);

    u64 initial_capacity = vector_capacity(vec);
    EXPECTED_TO_BE(VECTOR_DEFAULT_CAPACITY, initial_capacity);

    // Fill beyond initial capacity
    for (i32 i = 0; i < (i32)initial_capacity + 1; ++i) {
        vector_push_back_literal(vec, i);
    }

    u64 new_capacity = vector_capacity(vec);
    EXPECTED_TO_BE(initial_capacity * VECTOR_RESIZE_FACTOR, new_capacity);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_large_elements() {
    typedef struct large_struct {
        char data[1024];
    } large_struct;

    void* vec = vector_create(large_struct);

    large_struct ls;
    memset(ls.data, 'A', sizeof(ls.data) - 1);
    ls.data[sizeof(ls.data) - 1] = '\0';

    vector_push_back(vec, &ls);
    EXPECTED_TO_BE(1, vector_size(vec));

    large_struct* data = (large_struct*)vec;
    EXPECTED_TO_BE('A', data[0].data[0]);
    EXPECTED_TO_BE('A', data[0].data[100]);
    EXPECTED_TO_BE('\0', data[0].data[1023]);

    vector_destroy(vec);
    return TRUE;
}

// Performance benchmark tests
bool test_vector_push_back_benchmark() {
    const u64 num_elements = 1000000;
    void* vec = vector_create(u64);

    clock clk;
    clock_set(&clk);

    for (u64 i = 0; i < num_elements; ++i) {
        vector_push_back_literal(vec, i);
    }

    clock_update(&clk);

    EXPECTED_TO_BE(num_elements, vector_size(vec));
    LOGD("Push back benchmark: %llu elements in %lf seconds", num_elements, clk.elapsed);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_insert_benchmark() {
    const u64 num_elements = 10000;
    void* vec = vector_create(u64);

    clock clk;
    clock_set(&clk);

    // Insert at beginning (worst case)
    for (u64 i = 0; i < num_elements; ++i) {
        vector_insert_literal(vec, 0, i);
    }

    clock_update(&clk);

    EXPECTED_TO_BE(num_elements, vector_size(vec));
    LOGD("Insert at beginning benchmark: %llu elements in %lf seconds", num_elements, clk.elapsed);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_remove_benchmark() {
    const u64 num_elements = 10000;
    void* vec = vector_create(u64);

    // Fill vector
    for (u64 i = 0; i < num_elements; ++i) {
        vector_push_back_literal(vec, i);
    }

    clock clk;
    clock_set(&clk);

    // Remove from beginning (worst case)
    for (u64 i = 0; i < num_elements; ++i) {
        vector_remove(vec, 0);
    }

    clock_update(&clk);

    EXPECTED_TO_BE(0, vector_size(vec));
    LOGD("Remove from beginning benchmark: %llu elements in %lf seconds", num_elements, clk.elapsed);

    vector_destroy(vec);
    return TRUE;
}

bool test_vector_memory_usage() {
    const u64 num_elements = 1000;
    void* vec = vector_create(u64);

    // Test memory growth pattern
    u64 prev_capacity = vector_capacity(vec);
    u64 growth_count = 0;

    for (u64 i = 0; i < num_elements; ++i) {
        vector_push_back_literal(vec, i);

        u64 curr_capacity = vector_capacity(vec);
        if (curr_capacity > prev_capacity) {
            LOGD("Capacity grew from %llu to %llu at element %llu",
                 prev_capacity, curr_capacity, i + 1);
            prev_capacity = curr_capacity;
            growth_count++;
        }
    }

    LOGD("Total capacity growths: %llu for %llu elements", growth_count, num_elements);
    LOGD("Final capacity: %llu, utilization: %.2f%%",
         vector_capacity(vec),
         (f64)vector_size(vec) / vector_capacity(vec) * 100.0);

    vector_destroy(vec);
    return TRUE;
}

// Data type coverage tests
bool test_vector_all_integer_types() {
    void* vec_u8 = vector_create(u8);
    void* vec_u16 = vector_create(u16);
    void* vec_u32 = vector_create(u32);
    void* vec_u64 = vector_create(u64);
    void* vec_i8 = vector_create(i8);
    void* vec_i16 = vector_create(i16);
    void* vec_i32 = vector_create(i32);
    void* vec_i64 = vector_create(i64);

    vector_push_back_literal(vec_u8, (u8)255);
    vector_push_back_literal(vec_u16, (u16)65535);
    vector_push_back_literal(vec_u32, (u32)4294967295U);
    vector_push_back_literal(vec_u64, (u64)18446744073709551615ULL);

    vector_push_back_literal(vec_i8, (i8)-128);
    vector_push_back_literal(vec_i16, (i16)-32768);
    vector_push_back_literal(vec_i32, (i32)-2147483648);
    vector_push_back_literal(vec_i64, (i64)-9223372036854775807LL);

    EXPECTED_TO_BE(255, ((u8*)vec_u8)[0]);
    EXPECTED_TO_BE(65535, ((u16*)vec_u16)[0]);
    EXPECTED_TO_BE(4294967295U, ((u32*)vec_u32)[0]);
    EXPECTED_TO_BE(18446744073709551615ULL, ((u64*)vec_u64)[0]);

    EXPECTED_TO_BE(-128, ((i8*)vec_i8)[0]);
    EXPECTED_TO_BE(-32768, ((i16*)vec_i16)[0]);
    EXPECTED_TO_BE(-2147483648, ((i32*)vec_i32)[0]);
    EXPECTED_TO_BE(-9223372036854775807LL, ((i64*)vec_i64)[0]);

    vector_destroy(vec_u8);
    vector_destroy(vec_u16);
    vector_destroy(vec_u32);
    vector_destroy(vec_u64);
    vector_destroy(vec_i8);
    vector_destroy(vec_i16);
    vector_destroy(vec_i32);
    vector_destroy(vec_i64);

    return TRUE;
}

bool test_vector_float_types() {
    void* vec_f32 = vector_create(f32);
    void* vec_f64 = vector_create(f64);

    vector_push_back_literal(vec_f32, 3.14159f);
    vector_push_back_literal(vec_f64, 2.71828182845904523536);

    EXPECTED_FLOAT_TO_BE(3.14159f, ((f32*)vec_f32)[0], 0.00001f);
    EXPECTED_FLOAT_TO_BE(2.71828182845904523536, ((f64*)vec_f64)[0], 0.000000000001);

    vector_destroy(vec_f32);
    vector_destroy(vec_f64);

    return TRUE;
}

// Stress tests
bool test_vector_stress_mixed_operations() {
    void* vec = vector_create(i32);

    // Mix of operations
    for (i32 i = 0; i < 100; ++i) {
        vector_push_back_literal(vec, i);
    }

    // Remove every other element
    for (i32 i = vector_size(vec) - 1; i >= 0; i -= 2) {
        vector_remove(vec, i);
    }

    // Insert at random positions
    for (i32 i = 0; i < 25; ++i) {
        u64 pos = i % (vector_size(vec) + 1);
        vector_insert_literal(vec, pos, i + 1000);
    }

    // Verify vector is still functional
    EXPECTED_NOT_TO_BE(0, vector_size(vec));

    // Clear and rebuild
    vector_clear(vec);
    EXPECTED_TO_BE(0, vector_size(vec));

    for (i32 i = 0; i < 10; ++i) {
        vector_push_back_literal(vec, i);
    }

    EXPECTED_TO_BE(10, vector_size(vec));

    vector_destroy(vec);
    return TRUE;
}

// Test runner function
void register_vector_tests() {

    // Basic functionality
    test_manager_add(test_vector_create_destroy, "vector_create_destroy");
    test_manager_add(test_vector_reserve, "vector_reserve");
    test_manager_add(test_vector_push_back_integers, "vector_push_back_integers");
    test_manager_add(test_vector_push_back_floats, "vector_push_back_floats");
    test_manager_add(test_vector_push_back_structs, "vector_push_back_structs");
    test_manager_add(test_vector_pop_back, "vector_pop_back");
    test_manager_add(test_vector_insert, "vector_insert");
    test_manager_add(test_vector_remove, "vector_remove");
    test_manager_add(test_vector_resize, "vector_resize");
    test_manager_add(test_vector_shrink_to_fit, "vector_shrink_to_fit");
    test_manager_add(test_vector_clear, "vector_clear");

    // Advanced struct tests
    test_manager_add(test_vector_complex_structs, "vector_complex_structs");
    test_manager_add(test_vector_nested_structs, "vector_nested_structs");

    // Edge cases
    test_manager_add(test_vector_empty_operations, "vector_empty_operations");
    test_manager_add(test_vector_capacity_growth, "vector_capacity_growth");
    test_manager_add(test_vector_large_elements, "vector_large_elements");

    // Performance benchmarks
    test_manager_add(test_vector_push_back_benchmark, "vector_push_back_benchmark");
    test_manager_add(test_vector_insert_benchmark, "vector_insert_benchmark");
    test_manager_add(test_vector_remove_benchmark, "vector_remove_benchmark");
    test_manager_add(test_vector_memory_usage, "vector_memory_usage");

    // Data type coverage
    test_manager_add(test_vector_all_integer_types, "vector_all_integer_types");
    test_manager_add(test_vector_float_types, "vector_float_types");

    // Stress tests
    test_manager_add(test_vector_stress_mixed_operations, "vector_stress_mixed_operations");
}