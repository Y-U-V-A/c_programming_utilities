#include "test_manager.h"
#include "deque.h"
#include "zstring.h"
#include "logger.h"
#include "utils.h"
#include "clock.h"
#include "zmemory.h"

// Test data structures
typedef struct point {
    f32 x, y, z;
} point;

typedef struct person {
    char name[32];
    u32 age;
    f64 salary;
} person;

typedef struct large_struct {
    u64 data[128]; // 1KB struct
    char padding[24];
} large_struct;

/***
 *    ██████   █████  ███████ ██  ██████     ████████ ███████ ███████ ████████ ███████
 *    ██   ██ ██   ██ ██      ██ ██             ██    ██      ██         ██    ██
 *    ██████  ███████ ███████ ██ ██             ██    █████   ███████    ██    ███████
 *    ██   ██ ██   ██      ██ ██ ██             ██    ██           ██    ██         ██
 *    ██████  ██   ██ ███████ ██  ██████        ██    ███████ ███████    ██    ███████
 */

bool test_deque_create_destroy() {
    deque* dq = deque_create(i32);
    EXPECTED_NOT_TO_BE(0, (u64)dq);
    EXPECTED_TO_BE(0, deque_size(dq));
    deque_destroy(dq);
    return TRUE;
}

bool test_deque_push_back_basic() {
    deque* dq = deque_create(i32);

    i32 values[] = {10, 20, 30, 40, 50};
    for (u32 i = 0; i < 5; ++i) {
        deque_push_back(dq, &values[i]);
        EXPECTED_TO_BE(i + 1, deque_size(dq));
    }

    // Check values
    for (u32 i = 0; i < 5; ++i) {
        i32* data = (i32*)deque_front(dq);
        EXPECTED_TO_BE(values[i], data[i]);
    }

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_push_front_basic() {
    deque* dq = deque_create(i32);

    i32 values[] = {10, 20, 30, 40, 50};
    for (u32 i = 0; i < 5; ++i) {
        deque_push_front(dq, &values[i]);
        EXPECTED_TO_BE(i + 1, deque_size(dq));
    }

    // Values should be in reverse order
    for (u32 i = 0; i < 5; ++i) {
        i32* data = (i32*)deque_front(dq);
        EXPECTED_TO_BE(values[4 - i], data[i]);
    }

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_mixed_push() {
    deque* dq = deque_create(i32);

    i32 front1 = 100, front2 = 200;
    i32 back1 = 300, back2 = 400;

    deque_push_back(dq, &back1);   // [300]
    deque_push_front(dq, &front1); // [100, 300]
    deque_push_back(dq, &back2);   // [100, 300, 400]
    deque_push_front(dq, &front2); // [200, 100, 300, 400]

    EXPECTED_TO_BE(4, deque_size(dq));

    i32* data = (i32*)deque_front(dq);
    EXPECTED_TO_BE(200, data[0]);
    EXPECTED_TO_BE(100, data[1]);
    EXPECTED_TO_BE(300, data[2]);
    EXPECTED_TO_BE(400, data[3]);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_pop_back() {
    deque* dq = deque_create(i32);

    i32 values[] = {10, 20, 30};
    for (u32 i = 0; i < 3; ++i) {
        deque_push_back(dq, &values[i]);
    }

    EXPECTED_TO_BE(3, deque_size(dq));

    deque_pop_back(dq);
    EXPECTED_TO_BE(2, deque_size(dq));

    i32* back = (i32*)deque_back(dq);
    EXPECTED_TO_BE(20, *back);

    deque_pop_back(dq);
    EXPECTED_TO_BE(1, deque_size(dq));

    back = (i32*)deque_back(dq);
    EXPECTED_TO_BE(10, *back);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_pop_front() {
    deque* dq = deque_create(i32);

    i32 values[] = {10, 20, 30};
    for (u32 i = 0; i < 3; ++i) {
        deque_push_back(dq, &values[i]);
    }

    EXPECTED_TO_BE(3, deque_size(dq));

    deque_pop_front(dq);
    EXPECTED_TO_BE(2, deque_size(dq));

    i32* front = (i32*)deque_front(dq);
    EXPECTED_TO_BE(20, *front);

    deque_pop_front(dq);
    EXPECTED_TO_BE(1, deque_size(dq));

    front = (i32*)deque_front(dq);
    EXPECTED_TO_BE(30, *front);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_front_back_access() {
    deque* dq = deque_create(i32);

    i32 first = 100, last = 200;
    deque_push_back(dq, &first);
    deque_push_back(dq, &last);

    i32* front = (i32*)deque_front(dq);
    i32* back = (i32*)deque_back(dq);

    EXPECTED_TO_BE(100, *front);
    EXPECTED_TO_BE(200, *back);

    deque_destroy(dq);
    return TRUE;
}

/***
 *    ███████ ████████ ██████  ██    ██  ██████ ████████     ████████ ███████ ███████ ████████ ███████
 *    ██         ██    ██   ██ ██    ██ ██         ██           ██    ██      ██         ██    ██
 *    ███████    ██    ██████  ██    ██ ██         ██           ██    █████   ███████    ██    ███████
 *         ██    ██    ██   ██ ██    ██ ██         ██           ██    ██           ██    ██         ██
 *    ███████    ██    ██   ██  ██████   ██████    ██           ██    ███████ ███████    ██    ███████
 */

bool test_deque_struct_point() {
    deque* dq = deque_create(point);

    point p1 = {1.0f, 2.0f, 3.0f};
    point p2 = {4.0f, 5.0f, 6.0f};
    point p3 = {7.0f, 8.0f, 9.0f};

    deque_push_back(dq, &p1);
    deque_push_back(dq, &p2);
    deque_push_front(dq, &p3);

    EXPECTED_TO_BE(3, deque_size(dq));

    point* front = (point*)deque_front(dq);
    point* back = (point*)deque_back(dq);

    EXPECTED_FLOAT_TO_BE(7.0f, front->x, 0.001f);
    EXPECTED_FLOAT_TO_BE(8.0f, front->y, 0.001f);
    EXPECTED_FLOAT_TO_BE(9.0f, front->z, 0.001f);

    EXPECTED_FLOAT_TO_BE(4.0f, back->x, 0.001f);
    EXPECTED_FLOAT_TO_BE(5.0f, back->y, 0.001f);
    EXPECTED_FLOAT_TO_BE(6.0f, back->z, 0.001f);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_struct_person() {
    deque* dq = deque_create(person);

    person p1 = {"Alice", 25, 50000.0};
    person p2 = {"Bob", 30, 75000.0};
    person p3 = {"Charlie", 35, 100000.0};

    deque_push_back(dq, &p1);
    deque_push_front(dq, &p2);
    deque_push_back(dq, &p3);

    EXPECTED_TO_BE(3, deque_size(dq));

    person* data = (person*)deque_front(dq);
    EXPECTED_TO_BE(0, strcmp(data[0].name, "Bob"));
    EXPECTED_TO_BE(30, data[0].age);
    EXPECTED_FLOAT_TO_BE(75000.0, data[0].salary, 0.001);

    EXPECTED_TO_BE(0, strcmp(data[1].name, "Alice"));
    EXPECTED_TO_BE(25, data[1].age);

    EXPECTED_TO_BE(0, strcmp(data[2].name, "Charlie"));
    EXPECTED_TO_BE(35, data[2].age);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_large_struct() {
    deque* dq = deque_create(large_struct);

    large_struct ls1, ls2;
    for (u32 i = 0; i < 128; ++i) {
        ls1.data[i] = i;
        ls2.data[i] = i * 2;
    }

    deque_push_back(dq, &ls1);
    deque_push_back(dq, &ls2);

    EXPECTED_TO_BE(2, deque_size(dq));

    large_struct* data = (large_struct*)deque_front(dq);
    EXPECTED_TO_BE(0, data[0].data[0]);
    EXPECTED_TO_BE(127, data[0].data[127]);
    EXPECTED_TO_BE(0, data[1].data[0]);
    EXPECTED_TO_BE(254, data[1].data[127]);

    deque_destroy(dq);
    return TRUE;
}

/***
 *    ███████ ██████   ██████  ███████      ██████  █████  ███████ ███████ ███████
 *    ██      ██   ██ ██       ██          ██      ██   ██ ██      ██      ██
 *    █████   ██   ██ ██   ███ █████       ██      ███████ ███████ █████   ███████
 *    ██      ██   ██ ██    ██ ██          ██      ██   ██      ██ ██           ██
 *    ███████ ██████   ██████  ███████      ██████ ██   ██ ███████ ███████ ███████
 */

bool test_deque_empty_operations() {
    deque* dq = deque_create(i32);

    EXPECTED_TO_BE(0, deque_size(dq));

    // These should trigger assertions in debug mode
    // In a production test, you'd check for proper error handling

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_single_element() {
    deque* dq = deque_create(i32);

    i32 value = 42;
    deque_push_back(dq, &value);

    EXPECTED_TO_BE(1, deque_size(dq));

    i32* front = (i32*)deque_front(dq);
    i32* back = (i32*)deque_back(dq);

    EXPECTED_TO_BE(42, *front);
    EXPECTED_TO_BE(42, *back);
    EXPECTED_TO_BE((u64)front, (u64)back);

    deque_pop_back(dq);
    EXPECTED_TO_BE(0, deque_size(dq));

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_alternating_operations() {
    deque* dq = deque_create(i32);

    for (i32 i = 0; i < 10; ++i) {
        if (i % 2 == 0) {
            deque_push_back(dq, &i);
        } else {
            deque_push_front(dq, &i);
        }
    }

    EXPECTED_TO_BE(10, deque_size(dq));

    // Pop alternating
    for (i32 i = 0; i < 5; ++i) {
        if (i % 2 == 0) {
            deque_pop_front(dq);
        } else {
            deque_pop_back(dq);
        }
    }

    EXPECTED_TO_BE(5, deque_size(dq));

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_clear_via_pops() {
    deque* dq = deque_create(i32);

    // Fill deque
    for (i32 i = 0; i < 100; ++i) {
        deque_push_back(dq, &i);
    }

    EXPECTED_TO_BE(100, deque_size(dq));

    // Clear by popping from front
    for (i32 i = 0; i < 50; ++i) {
        deque_pop_front(dq);
    }

    EXPECTED_TO_BE(50, deque_size(dq));

    // Clear by popping from back
    for (i32 i = 0; i < 50; ++i) {
        deque_pop_back(dq);
    }

    EXPECTED_TO_BE(0, deque_size(dq));

    deque_destroy(dq);
    return TRUE;
}

/***
 *    ██████  ███████ ██████  ███████  ██████  ██████  ███    ███  █████  ███    ██  ██████ ███████
 *    ██   ██ ██      ██   ██ ██      ██    ██ ██   ██ ████  ████ ██   ██ ████   ██ ██      ██
 *    ██████  █████   ██████  █████   ██    ██ ██████  ██ ████ ██ ███████ ██ ██  ██ ██      █████
 *    ██      ██      ██   ██ ██      ██    ██ ██   ██ ██  ██  ██ ██   ██ ██  ██ ██ ██      ██
 *    ██      ███████ ██   ██ ██       ██████  ██   ██ ██      ██ ██   ██ ██   ████  ██████ ███████
 */

bool test_deque_performance_push_back() {
    deque* dq = deque_create(i32);
    clock clk;

    const u32 N = 100000;
    clock_set(&clk);

    for (u32 i = 0; i < N; ++i) {
        deque_push_back(dq, &i);
    }

    clock_update(&clk);
    EXPECTED_TO_BE(N, deque_size(dq));

    LOGD("push_back %u elements: %f ms", N, clk.elapsed * 1000.0);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_performance_push_front() {
    deque* dq = deque_create(i32);
    clock clk;

    const u32 N = 100000;
    clock_set(&clk);

    for (u32 i = 0; i < N; ++i) {
        deque_push_front(dq, &i);
    }

    clock_update(&clk);
    EXPECTED_TO_BE(N, deque_size(dq));

    LOGD("push_front %u elements: %f ms", N, clk.elapsed * 1000.0);

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_performance_mixed_operations() {
    deque* dq = deque_create(i32);
    clock clk;

    const u32 N = 50000;
    clock_set(&clk);

    // Mixed operations
    for (u32 i = 0; i < N; ++i) {
        if (i % 4 == 0)
            deque_push_back(dq, &i);
        else if (i % 4 == 1)
            deque_push_front(dq, &i);
        else if (i % 4 == 2 && deque_size(dq) > 0)
            deque_pop_back(dq);
        else if (i % 4 == 3 && deque_size(dq) > 0)
            deque_pop_front(dq);
    }

    clock_update(&clk);

    LOGD("mixed operations %u iterations: %f ms, final size: %llu",
         N, clk.elapsed * 1000.0, deque_size(dq));

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_performance_large_structs() {
    deque* dq = deque_create(large_struct);
    clock clk;

    const u32 N = 10000;
    large_struct ls;
    for (u32 i = 0; i < 128; ++i) {
        ls.data[i] = i;
    }

    clock_set(&clk);

    for (u32 i = 0; i < N; ++i) {
        if (i % 2 == 0) {
            deque_push_back(dq, &ls);
        } else {
            deque_push_front(dq, &ls);
        }
    }

    clock_update(&clk);
    EXPECTED_TO_BE(N, deque_size(dq));

    LOGD("large_struct operations %u elements: %f ms", N, clk.elapsed * 1000.0);

    deque_destroy(dq);
    return TRUE;
}

/***
 *    ███████ ████████ ██████  ███████ ███████ ███████     ████████ ███████ ███████ ████████ ███████
 *    ██         ██    ██   ██ ██      ██      ██             ██    ██      ██         ██    ██
 *    ███████    ██    ██████  █████   ███████ ███████        ██    █████   ███████    ██    ███████
 *         ██    ██    ██   ██ ██           ██      ██        ██    ██           ██    ██         ██
 *    ███████    ██    ██   ██ ███████ ███████ ███████        ██    ███████ ███████    ██    ███████
 */

bool test_deque_stress_operations() {
    deque* dq = deque_create(u64);

    const u32 operations = 100000;
    u32 push_count = 0;
    u32 pop_count = 0;

    random_seed(42); // Deterministic random

    for (u32 i = 0; i < operations; ++i) {
        i32 op = random() % 4;
        u64 value = (u64)i;

        if (op == 0) { // push_back
            deque_push_back(dq, &value);
            push_count++;
        } else if (op == 1) { // push_front
            deque_push_front(dq, &value);
            push_count++;
        } else if (op == 2 && deque_size(dq) > 0) { // pop_back
            deque_pop_back(dq);
            pop_count++;
        } else if (op == 3 && deque_size(dq) > 0) { // pop_front
            deque_pop_front(dq);
            pop_count++;
        }

        // Verify size consistency
        EXPECTED_TO_BE(push_count - pop_count, deque_size(dq));
    }

    LOGD("stress test: %u pushes, %u pops, final size: %llu",
         push_count, pop_count, deque_size(dq));

    deque_destroy(dq);
    return TRUE;
}

bool test_deque_memory_pattern() {
    deque* dq = deque_create(u64);

    // Test memory pattern with known values
    for (u64 i = 0; i < 1000; ++i) {
        deque_push_back(dq, &i);
    }

    // Verify all values are correct
    u64* data = (u64*)deque_front(dq);
    for (u64 i = 0; i < 1000; ++i) {
        EXPECTED_TO_BE(i, data[i]);
    }

    // Remove some from front, add some to back
    for (u32 i = 0; i < 100; ++i) {
        deque_pop_front(dq);
    }

    for (u64 i = 1000; i < 1100; ++i) {
        deque_push_back(dq, &i);
    }

    // Verify pattern
    data = (u64*)deque_front(dq);
    for (u64 i = 0; i < 1000; ++i) {
        EXPECTED_TO_BE(i + 100, data[i]);
    }

    deque_destroy(dq);
    return TRUE;
}

/***
 *    ██████   █████  ████████  █████      ████████ ██    ██ ██████  ███████     ████████ ███████ ███████ ████████ ███████
 *    ██   ██ ██   ██    ██    ██   ██        ██     ██  ██  ██   ██ ██             ██    ██      ██         ██    ██
 *    ██   ██ ███████    ██    ███████        ██      ████   ██████  █████          ██    █████   ███████    ██    ███████
 *    ██   ██ ██   ██    ██    ██   ██        ██       ██    ██      ██             ██    ██           ██    ██         ██
 *    ██████  ██   ██    ██    ██   ██        ██       ██    ██      ███████        ██    ███████ ███████    ██    ███████
 */

bool test_deque_different_numeric_types() {
    // Test with different numeric types
    deque* dq_u8 = deque_create(u8);
    deque* dq_u16 = deque_create(u16);
    deque* dq_u32 = deque_create(u32);
    deque* dq_f32 = deque_create(f32);
    deque* dq_f64 = deque_create(f64);

    u8 val_u8 = 255;
    u16 val_u16 = 65535;
    u32 val_u32 = 4294967295U;
    f32 val_f32 = 3.14159f;
    f64 val_f64 = 2.71828182845904523536;

    deque_push_back(dq_u8, &val_u8);
    deque_push_back(dq_u16, &val_u16);
    deque_push_back(dq_u32, &val_u32);
    deque_push_back(dq_f32, &val_f32);
    deque_push_back(dq_f64, &val_f64);

    EXPECTED_TO_BE(255, *(u8*)deque_front(dq_u8));
    EXPECTED_TO_BE(65535, *(u16*)deque_front(dq_u16));
    EXPECTED_TO_BE(4294967295U, *(u32*)deque_front(dq_u32));
    EXPECTED_FLOAT_TO_BE(3.14159f, *(f32*)deque_front(dq_f32), 0.00001f);
    EXPECTED_FLOAT_TO_BE(2.71828182845904523536, *(f64*)deque_front(dq_f64), 0.00000000000001);

    deque_destroy(dq_u8);
    deque_destroy(dq_u16);
    deque_destroy(dq_u32);
    deque_destroy(dq_f32);
    deque_destroy(dq_f64);

    return TRUE;
}

bool test_deque_pointer_types() {
    deque* dq = deque_create(i32*);

    i32 values[] = {10, 20, 30, 40, 50};
    i32* ptrs[] = {&values[0], &values[1], &values[2], &values[3], &values[4]};

    for (u32 i = 0; i < 5; ++i) {
        deque_push_back(dq, &ptrs[i]);
    }

    EXPECTED_TO_BE(5, deque_size(dq));

    i32** data = (i32**)deque_front(dq);
    for (u32 i = 0; i < 5; ++i) {
        EXPECTED_TO_BE(values[i], *data[i]);
        EXPECTED_TO_BE((u64)ptrs[i], (u64)data[i]);
    }
    
    deque_destroy(dq);
    return TRUE;
}

/***
 *    ████████ ███████ ███████ ████████     ██████  ███████  ██████  ██ ███████ ████████ ███████  █████  ████████ ██  ██████  ███    ██ 
 *       ██    ██      ██         ██        ██   ██ ██      ██       ██ ██         ██    ██      ██   ██    ██    ██ ██    ██ ████   ██ 
 *       ██    █████   ███████    ██        ██████  █████   ██   ███ ██ ███████    ██    ██████  ███████    ██    ██ ██    ██ ██ ██  ██ 
 *       ██    ██           ██    ██        ██   ██ ██      ██    ██ ██      ██    ██    ██      ██   ██    ██    ██ ██    ██ ██  ██ ██ 
 *       ██    ███████ ███████    ██        ██   ██ ███████  ██████  ██ ███████    ██    ███████ ██   ██    ██    ██  ██████  ██   ████ 
 */

void register_deque_tests() {
    // Basic functionality
    test_manager_add(test_deque_create_destroy, "deque_create_destroy");
    test_manager_add(test_deque_push_back_basic, "deque_push_back_basic");
    test_manager_add(test_deque_push_front_basic, "deque_push_front_basic");
    test_manager_add(test_deque_mixed_push, "deque_mixed_push");
    test_manager_add(test_deque_pop_back, "deque_pop_back");
    test_manager_add(test_deque_pop_front, "deque_pop_front");
    test_manager_add(test_deque_front_back_access, "deque_front_back_access");
    
    // Struct tests
    test_manager_add(test_deque_struct_point, "deque_struct_point");
    test_manager_add(test_deque_struct_person, "deque_struct_person");
    test_manager_add(test_deque_large_struct, "deque_large_struct");
    
    // Edge cases
    test_manager_add(test_deque_empty_operations,"test_deque_empty_operations");
    test_manager_add(test_deque_single_element,"test_deque_single_element");
    test_manager_add(test_deque_single_element,"test_deque_single_element");
    test_manager_add(test_deque_alternating_operations,"test_deque_alternating_operations");
    test_manager_add(test_deque_clear_via_pops,"test_deque_clear_via_pops");
    test_manager_add(test_deque_performance_push_back,"test_deque_performance_push_back");
    test_manager_add(test_deque_performance_push_front,"test_deque_performance_push_front");
    test_manager_add(test_deque_performance_mixed_operations,"test_deque_performance_mixed_operations");
    test_manager_add(test_deque_performance_large_structs,"test_deque_performance_large_structs");
    test_manager_add(test_deque_stress_operations,"test_deque_stress_operations");
    test_manager_add(test_deque_memory_pattern,"test_deque_memory_pattern");
    test_manager_add(test_deque_different_numeric_types,"test_deque_different_numeric_types");
    test_manager_add(test_deque_pointer_types,"test_deque_pointer_types");

}