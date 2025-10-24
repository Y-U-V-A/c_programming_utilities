#include "test_manager.h"
#include "stack.h"
#include "zstring.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct {
    i32 x, y, z;
} vec3;

typedef struct {
    char name[32];
    u32 age;
    f64 salary;
} employee;

typedef struct {
    u8 r, g, b, a;
} color;

typedef struct {
    f32 matrix[4][4];
    vec3 position;
    f32 scale;
} transform;

// Helper functions for test data generation
vec3 create_vec3(i32 x, i32 y, i32 z) {
    vec3 p = {x, y, z};
    return p;
}

employee create_employee(const char* name, u32 age, f64 salary) {
    employee emp = {0};
    strncpy(emp.name, name, sizeof(emp.name) - 1);
    emp.age = age;
    emp.salary = salary;
    return emp;
}

color create_color(u8 r, u8 g, u8 b, u8 a) {
    color c = {r, g, b, a};
    return c;
}

/***
 *    ██████   █████  ███████ ██  ██████     ████████ ███████ ███████ ████████ ███████
 *    ██   ██ ██   ██ ██      ██ ██             ██    ██      ██         ██    ██
 *    ██████  ███████ ███████ ██ ██             ██    █████   ███████    ██    ███████
 *    ██   ██ ██   ██      ██ ██ ██             ██    ██           ██    ██         ██
 *    ██████  ██   ██ ███████ ██  ██████        ██    ███████ ███████    ██    ███████
 *
 *
 */

// Test 1: Basic stack creation and destruction
bool test_stack_create_destroy() {
    stack* stk = stack_create(i32);
    EXPECTED_NOT_TO_BE(0, (u64)stk);
    EXPECTED_TO_BE(0, stack_size(stk));
    stack_destroy(stk);
    return TRUE;
}

// Test 2: Single element operations
bool test_stack_single_element() {
    stack* stk = stack_create(i32);
    i32 value = 42;

    stack_push(stk, &value);
    EXPECTED_TO_BE(1, stack_size(stk));

    i32* top = (i32*)stack_top(stk);
    EXPECTED_TO_BE(42, *top);

    stack_pop(stk);
    EXPECTED_TO_BE(0, stack_size(stk));

    stack_destroy(stk);
    return TRUE;
}

// Test 3: Multiple push/pop operations
bool test_stack_multiple_operations() {
    stack* stk = stack_create(i32);

    for (i32 i = 0; i < 10; i++) {
        stack_push(stk, &i);
        EXPECTED_TO_BE(i + 1, stack_size(stk));

        i32* top = (i32*)stack_top(stk);
        EXPECTED_TO_BE(i, *top);
    }

    for (i32 i = 9; i >= 0; i--) {
        i32* top = (i32*)stack_top(stk);
        EXPECTED_TO_BE(i, *top);
        stack_pop(stk);
        EXPECTED_TO_BE(i, stack_size(stk));
    }

    stack_destroy(stk);
    return TRUE;
}

// Test 4: LIFO (Last In, First Out) behavior verification
bool test_stack_lifo_behavior() {
    stack* stk = stack_create(i32);
    i32 values[] = {1, 2, 3, 4, 5};

    // Push values
    for (i32 i = 0; i < 5; i++) {
        stack_push(stk, &values[i]);
    }

    // Pop values and verify LIFO order
    for (i32 i = 4; i >= 0; i--) {
        i32* top = (i32*)stack_top(stk);
        EXPECTED_TO_BE(values[i], *top);
        stack_pop(stk);
    }

    stack_destroy(stk);
    return TRUE;
}

// Test 5: Different primitive data types
bool test_stack_primitive_types() {
    // Test u8
    stack* u8_stk = stack_create(u8);
    u8 u8_val = 255;
    stack_push(u8_stk, &u8_val);
    EXPECTED_TO_BE(255, *(u8*)stack_top(u8_stk));
    stack_destroy(u8_stk);

    // Test u16
    stack* u16_stk = stack_create(u16);
    u16 u16_val = 65535;
    stack_push(u16_stk, &u16_val);
    EXPECTED_TO_BE(65535, *(u16*)stack_top(u16_stk));
    stack_destroy(u16_stk);

    // Test u32
    stack* u32_stk = stack_create(u32);
    u32 u32_val = 4294967295U;
    stack_push(u32_stk, &u32_val);
    EXPECTED_TO_BE(4294967295U, *(u32*)stack_top(u32_stk));
    stack_destroy(u32_stk);

    // Test u64
    stack* u64_stk = stack_create(u64);
    u64 u64_val = 18446744073709551615ULL;
    stack_push(u64_stk, &u64_val);
    EXPECTED_TO_BE(18446744073709551615ULL, *(u64*)stack_top(u64_stk));
    stack_destroy(u64_stk);

    // Test f32
    stack* f32_stk = stack_create(f32);
    f32 f32_val = 3.14159f;
    stack_push(f32_stk, &f32_val);
    EXPECTED_FLOAT_TO_BE(3.14159f, *(f32*)stack_top(f32_stk), 0.00001f);
    stack_destroy(f32_stk);

    // Test f64
    stack* f64_stk = stack_create(f64);
    f64 f64_val = 2.718281828459045;
    stack_push(f64_stk, &f64_val);
    EXPECTED_FLOAT_TO_BE(2.718281828459045, *(f64*)stack_top(f64_stk), 0.000000000000001);
    stack_destroy(f64_stk);

    return TRUE;
}

// Test 6: Struct data types
bool test_stack_struct_types() {
    // Test vec3 struct
    stack* point_stk = stack_create(vec3);
    vec3 p1 = create_vec3(1, 2, 3);
    vec3 p2 = create_vec3(4, 5, 6);

    stack_push(point_stk, &p1);
    stack_push(point_stk, &p2);

    vec3* top = (vec3*)stack_top(point_stk);
    EXPECTED_TO_BE(4, top->x);
    EXPECTED_TO_BE(5, top->y);
    EXPECTED_TO_BE(6, top->z);

    stack_pop(point_stk);
    top = (vec3*)stack_top(point_stk);
    EXPECTED_TO_BE(1, top->x);
    EXPECTED_TO_BE(2, top->y);
    EXPECTED_TO_BE(3, top->z);

    stack_destroy(point_stk);
    return TRUE;
}

// Test 7: Complex struct with strings and mixed types
bool test_stack_complex_struct() {
    stack* emp_stk = stack_create(employee);

    employee emp1 = create_employee("John Doe", 30, 75000.50);
    employee emp2 = create_employee("Jane Smith", 25, 82000.75);

    stack_push(emp_stk, &emp1);
    stack_push(emp_stk, &emp2);

    employee* top = (employee*)stack_top(emp_stk);
    EXPECTED_TO_BE(0, strcmp(top->name, "Jane Smith"));
    EXPECTED_TO_BE(25, top->age);
    EXPECTED_FLOAT_TO_BE(82000.75, top->salary, 0.01);

    stack_pop(emp_stk);
    top = (employee*)stack_top(emp_stk);
    EXPECTED_TO_BE(0, strcmp(top->name, "John Doe"));
    EXPECTED_TO_BE(30, top->age);
    EXPECTED_FLOAT_TO_BE(75000.50, top->salary, 0.01);

    stack_destroy(emp_stk);
    return TRUE;
}

// Test 8: Large data structure (transform matrix)
bool test_stack_large_struct() {
    stack* transform_stk = stack_create(transform);

    transform t1 = {0};
    // Initialize identity matrix
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            t1.matrix[i][j] = (i == j) ? 1.0f : 0.0f;
        }
    }
    t1.position = create_vec3(10, 20, 30);
    t1.scale = 2.5f;

    stack_push(transform_stk, &t1);

    transform* top = (transform*)stack_top(transform_stk);
    EXPECTED_FLOAT_TO_BE(1.0f, top->matrix[0][0], 0.001f);
    EXPECTED_FLOAT_TO_BE(0.0f, top->matrix[0][1], 0.001f);
    EXPECTED_TO_BE(10, top->position.x);
    EXPECTED_TO_BE(20, top->position.y);
    EXPECTED_TO_BE(30, top->position.z);
    EXPECTED_FLOAT_TO_BE(2.5f, top->scale, 0.001f);

    stack_destroy(transform_stk);
    return TRUE;
}

// Test 9: Pointer data type
bool test_stack_pointer_type() {
    stack* ptr_stk = stack_create(void*);

    i32 value1 = 100;
    i32 value2 = 200;
    void* ptr1 = &value1;
    void* ptr2 = &value2;

    stack_push(ptr_stk, &ptr1);
    stack_push(ptr_stk, &ptr2);

    void** top = (void**)stack_top(ptr_stk);
    EXPECTED_TO_BE(200, *(i32*)(*top));

    stack_pop(ptr_stk);
    top = (void**)stack_top(ptr_stk);
    EXPECTED_TO_BE(100, *(i32*)(*top));

    stack_destroy(ptr_stk);
    return TRUE;
}

/***
 *    ███████ ████████ ██████  ███████ ███████ ███████     ████████ ███████ ███████ ████████ ███████
 *    ██         ██    ██   ██ ██      ██      ██             ██    ██      ██         ██    ██
 *    ███████    ██    ██████  █████   ███████ ███████        ██    █████   ███████    ██    ███████
 *         ██    ██    ██   ██ ██           ██      ██        ██    ██           ██    ██         ██
 *    ███████    ██    ██   ██ ███████ ███████ ███████        ██    ███████ ███████    ██    ███████
 *
 *
 */

// Test 10: Stack overflow simulation (large number of elements)
bool test_stack_stress_large_elements() {
    stack* stk = stack_create(u64);
    const u64 num_elements = 100000;

    // Push large number of elements
    for (u64 i = 0; i < num_elements; i++) {
        stack_push(stk, &i);
        if (i % 10000 == 0) {
            EXPECTED_TO_BE(i + 1, stack_size(stk));
        }
    }

    EXPECTED_TO_BE(num_elements, stack_size(stk));

    // Verify top element
    u64* top = (u64*)stack_top(stk);
    EXPECTED_TO_BE(num_elements - 1, *top);

    // Pop all elements and verify
    for (u64 i = num_elements - 1; i > num_elements - 1000; i--) {
        u64* current_top = (u64*)stack_top(stk);
        EXPECTED_TO_BE(i, *current_top);
        stack_pop(stk);
    }

    stack_destroy(stk);
    return TRUE;
}

// Test 11: Memory stress test with complex structures
bool test_stack_memory_stress() {
    stack* stk = stack_create(employee);
    const u32 num_employees = 10000;

    char name_buffer[32];
    for (u32 i = 0; i < num_employees; i++) {
        log_buffer(name_buffer, sizeof(name_buffer), "Employee_%u", i);
        employee emp = create_employee(name_buffer, 20 + (i % 50), 30000.0 + (i * 10.5));
        stack_push(stk, &emp);
    }

    EXPECTED_TO_BE(num_employees, stack_size(stk));

    // Verify some random elements
    for (u32 i = 0; i < 100; i++) {
        employee* top = (employee*)stack_top(stk);
        u32 expected_idx = num_employees - 1 - i;
        log_buffer(name_buffer, sizeof(name_buffer), "Employee_%u", expected_idx);
        EXPECTED_TO_BE(0, strcmp(top->name, name_buffer));
        EXPECTED_TO_BE(20 + (expected_idx % 50), top->age);
        EXPECTED_FLOAT_TO_BE(30000.0 + (expected_idx * 10.5), top->salary, 0.1);
        stack_pop(stk);
    }

    stack_destroy(stk);
    return TRUE;
}

// Test 12: Rapid push/pop operations
bool test_stack_rapid_operations() {
    stack* stk = stack_create(i32);
    const u32 iterations = 50000;

    for (u32 cycle = 0; cycle < 100; cycle++) {
        // Push phase
        for (u32 i = 0; i < iterations; i++) {
            i32 value = (i32)(cycle * iterations + i);
            stack_push(stk, &value);
        }

        EXPECTED_TO_BE(iterations, stack_size(stk));

        // Pop phase
        for (u32 i = 0; i < iterations; i++) {
            stack_pop(stk);
        }

        EXPECTED_TO_BE(0, stack_size(stk));
    }

    stack_destroy(stk);
    return TRUE;
}

/***
 *    ██████  ███████ ███    ██  ██████ ██   ██ ███    ███  █████  ██████  ██   ██ ███████
 *    ██   ██ ██      ████   ██ ██      ██   ██ ████  ████ ██   ██ ██   ██ ██  ██  ██
 *    ██████  █████   ██ ██  ██ ██      ███████ ██ ████ ██ ███████ ██████  █████   ███████
 *    ██   ██ ██      ██  ██ ██ ██      ██   ██ ██  ██  ██ ██   ██ ██   ██ ██  ██       ██
 *    ██████  ███████ ██   ████  ██████ ██   ██ ██      ██ ██   ██ ██   ██ ██   ██ ███████
 *
 *
 */

// Benchmark 1: Push operations performance
bool benchmark_stack_push_performance() {
    stack* stk = stack_create(u64);
    const u64 num_operations = 1000000;
    clock clk;

    LOGI("Starting push benchmark with %llu operations", num_operations);
    clock_set(&clk);

    for (u64 i = 0; i < num_operations; i++) {
        stack_push(stk, &i);
    }

    clock_update(&clk);
    PRINT_TIME("Push benchmark completed", clk.elapsed);
    LOGI("Push operations per second: %.0f", num_operations / clk.elapsed);

    stack_destroy(stk);
    return TRUE;
}

// Benchmark 2: Pop operations performance
bool benchmark_stack_pop_performance() {
    stack* stk = stack_create(u64);
    const u64 num_operations = 1000000;
    clock clk;

    // Setup: fill the stack
    for (u64 i = 0; i < num_operations; i++) {
        stack_push(stk, &i);
    }

    LOGI("Starting pop benchmark with %llu operations", num_operations);
    clock_set(&clk);

    for (u64 i = 0; i < num_operations; i++) {
        stack_pop(stk);
    }

    clock_update(&clk);
    PRINT_TIME("Pop benchmark completed", clk.elapsed);
    LOGI("Pop operations per second: %.0f", num_operations / clk.elapsed);

    stack_destroy(stk);
    return TRUE;
}

// Benchmark 3: Top access performance
bool benchmark_stack_top_performance() {
    stack* stk = stack_create(u64);
    const u64 num_operations = 10000000;
    const u64 stack_size = 1000;
    clock clk;

    // Setup: fill the stack
    for (u64 i = 0; i < stack_size; i++) {
        stack_push(stk, &i);
    }

    LOGI("Starting top access benchmark with %llu operations", num_operations);
    clock_set(&clk);

    for (u64 i = 0; i < num_operations; i++) {
        volatile u64* top = (u64*)stack_top(stk);
        (void)top; // Prevent optimization
    }

    clock_update(&clk);
    PRINT_TIME("Top access benchmark completed", clk.elapsed);
    LOGI("Top access operations per second: %.0f", num_operations / clk.elapsed);

    stack_destroy(stk);
    return TRUE;
}

// Benchmark 4: Mixed operations performance
bool benchmark_stack_mixed_operations() {
    stack* stk = stack_create(u64);
    const u64 num_cycles = 100000;
    clock clk;

    LOGI("Starting mixed operations benchmark with %llu cycles", num_cycles);
    clock_set(&clk);

    for (u64 cycle = 0; cycle < num_cycles; cycle++) {
        // Push 10 elements
        for (u64 i = 0; i < 10; i++) {
            u64 value = cycle * 10 + i;
            stack_push(stk, &value);
        }

        // Access top 5 times
        for (u64 i = 0; i < 5; i++) {
            volatile u64* top = (u64*)stack_top(stk);
            (void)top;
        }

        // Pop 5 elements
        for (u64 i = 0; i < 5; i++) {
            stack_pop(stk);
        }
    }

    clock_update(&clk);
    PRINT_TIME("Mixed operations benchmark completed", clk.elapsed);
    LOGI("Mixed operation cycles per second: %.0f", num_cycles / clk.elapsed);

    stack_destroy(stk);
    return TRUE;
}

// Benchmark 5: Large struct operations performance
bool benchmark_stack_large_struct_performance() {
    stack* stk = stack_create(transform);
    const u32 num_operations = 100000;
    clock clk;

    LOGI("Starting large struct benchmark with %u operations", num_operations);
    clock_set(&clk);

    for (u32 i = 0; i < num_operations; i++) {
        transform t = {0};
        // Initialize with some data
        t.position = create_vec3(i, i * 2, i * 3);
        t.scale = (f32)i * 0.1f;
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                t.matrix[row][col] = (row == col) ? 1.0f : 0.0f;
            }
        }

        stack_push(stk, &t);

        if (i % 2 == 1) { // Pop every other element
            stack_pop(stk);
        }
    }

    clock_update(&clk);
    PRINT_TIME("Large struct benchmark completed", clk.elapsed);
    LOGI("Large struct operations per second: %.0f", num_operations / clk.elapsed);

    stack_destroy(stk);
    return TRUE;
}

/***
 *    ███████ ██████  ██████   ██████  ██████      ████████ ███████ ███████ ████████ ███████
 *    ██      ██   ██ ██   ██ ██    ██ ██   ██        ██    ██      ██         ██    ██
 *    █████   ██████  ██████  ██    ██ ██████         ██    █████   ███████    ██    ███████
 *    ██      ██   ██ ██   ██ ██    ██ ██   ██        ██    ██           ██    ██         ██
 *    ███████ ██   ██ ██   ██  ██████  ██   ██        ██    ███████ ███████    ██    ███████
 *
 *
 */

// Note: These tests would normally cause crashes/assertions
// They are commented out but show what error conditions should be tested
// in a production environment with proper error handling

/*
bool test_stack_pop_empty() {
    stack* stk = stack_create(i32);
    // This should trigger an assertion/error
    // stack_pop(stk);
    stack_destroy(stk);
    return TRUE;
}

bool test_stack_top_empty() {
    stack* stk = stack_create(i32);
    // This should trigger an assertion/error
    // void* top = stack_top(stk);
    stack_destroy(stk);
    return TRUE;
}
*/

/***
 *    ████████ ███████ ███████ ████████     ██████  ███████  ██████  ██ ███████ ████████ ██████   █████  ████████ ██  ██████  ███    ██
 *       ██    ██      ██         ██        ██   ██ ██      ██       ██ ██         ██    ██   ██ ██   ██    ██    ██ ██    ██ ████   ██
 *       ██    █████   ███████    ██        ██████  █████   ██   ███ ██ ███████    ██    ██████  ███████    ██    ██ ██    ██ ██ ██  ██
 *       ██    ██           ██    ██        ██   ██ ██      ██    ██ ██      ██    ██    ██   ██ ██   ██    ██    ██ ██    ██ ██  ██ ██
 *       ██    ███████ ███████    ██        ██   ██ ███████  ██████  ██ ███████    ██    ██   ██ ██   ██    ██    ██  ██████  ██   ████
 *
 *
 */

void register_stack_tests() {
    
    // Basic functionality tests
    test_manager_add(test_stack_create_destroy, "test_stack_create_destroy");
    test_manager_add(test_stack_single_element, "test_stack_single_element");
    test_manager_add(test_stack_multiple_operations, "test_stack_multiple_operations");
    test_manager_add(test_stack_lifo_behavior, "test_stack_lifo_behavior");
    
    // Data type tests
    test_manager_add(test_stack_primitive_types, "test_stack_primitive_types");
    test_manager_add(test_stack_struct_types, "test_stack_struct_types");
    test_manager_add(test_stack_complex_struct, "test_stack_complex_struct");
    test_manager_add(test_stack_large_struct, "test_stack_large_struct");
    test_manager_add(test_stack_pointer_type, "test_stack_pointer_type");
    
    // Stress tests
    test_manager_add(test_stack_stress_large_elements, "test_stack_stress_large_elements");
    test_manager_add(test_stack_memory_stress, "test_stack_memory_stress");
    test_manager_add(test_stack_rapid_operations, "test_stack_rapid_operations");
    
    // Benchmark tests
    test_manager_add(benchmark_stack_push_performance, "benchmark_stack_push_performance");
    test_manager_add(benchmark_stack_pop_performance, "benchmark_stack_pop_performance");
    test_manager_add(benchmark_stack_top_performance, "benchmark_stack_top_performance");
    test_manager_add(benchmark_stack_mixed_operations, "benchmark_stack_mixed_operations");
    test_manager_add(benchmark_stack_large_struct_performance, "benchmark_stack_large_struct_performance");
    
}