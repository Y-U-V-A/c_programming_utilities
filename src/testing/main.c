#include "test_functions.h"
#include "test_manager.h"
#include "zmemory.h"

int main() {
    zmemory_init();

    test_manager_init(512);

    // register_zmemory_tests();

    // register_vector_tests();

    // register_unordered_map_tests();

    // register_stack_tests();

    // register_queue_tests();

    // register_priority_queue_tests();

    // register_map_tests();

    // register_deque_tests();

    // register_set_tests();

    // register_unordered_set_tests();

    // register_linear_allocator_tests();

    register_freelist_tests();

    test_manager_run();

    test_manager_shutdown();

    zmemory_shutdown();
}