#ifndef LOGGER__H
#define LOGGER__H

#include "defines.h"

#define LOGE(msg_fmt, ...) log_stdout("\033[31m" msg_fmt "\033[0m\n", ##__VA_ARGS__)
#define LOGW(msg_fmt, ...) log_stdout("\033[33m" msg_fmt "\033[0m\n", ##__VA_ARGS__)
#define LOGI(msg_fmt, ...) log_stdout("\033[37m" msg_fmt "\033[0m\n", ##__VA_ARGS__)
#define LOGD(msg_fmt, ...) log_stdout("\033[34m" msg_fmt "\033[0m\n", ##__VA_ARGS__)
#define LOGT(msg_fmt, ...) log_stdout("\033[32m" msg_fmt "\033[0m\n", ##__VA_ARGS__)

/***
 *    ██       ██████   ██████   ██████  ███████ ██████
 *    ██      ██    ██ ██       ██       ██      ██   ██
 *    ██      ██    ██ ██   ███ ██   ███ █████   ██████
 *    ██      ██    ██ ██    ██ ██    ██ ██      ██   ██
 *    ███████  ██████   ██████   ██████  ███████ ██   ██
 *
 *
 */

void log_stdout(char* msg_fmt, ...);

void log_stderr(char* msg_fmt, ...);

void log_file(FILE* file, char* msg_fmt, ...);

u32 log_buffer(char* buffer, u32 buffer_size, char* msg_fmt, ...);

/***
 *     █████  ███████ ███████ ███████ ██████  ████████ ███████
 *    ██   ██ ██      ██      ██      ██   ██    ██    ██
 *    ███████ ███████ ███████ █████   ██████     ██    ███████
 *    ██   ██      ██      ██ ██      ██   ██    ██         ██
 *    ██   ██ ███████ ███████ ███████ ██   ██    ██    ███████
 *
 *
 */

#define DEBUG_BREAK __builtin_trap()

#define GLUE_(a, b) a##b
#define GLUE(a, b) GLUE_(a, b)

#define STATIC_ASSERT(exp) enum {                       \
    GLUE(static_assert_, __LINE__) = 1 / (int)(!!(exp)) \
}

STATIC_ASSERT(sizeof(i8) == 1);
STATIC_ASSERT(sizeof(i16) == 2);
STATIC_ASSERT(sizeof(i32) == 4);
STATIC_ASSERT(sizeof(i64) == 8);

STATIC_ASSERT(sizeof(u8) == 1);
STATIC_ASSERT(sizeof(u16) == 2);
STATIC_ASSERT(sizeof(u32) == 4);
STATIC_ASSERT(sizeof(u64) == 8);

STATIC_ASSERT(sizeof(f32) == 4);
STATIC_ASSERT(sizeof(f64) == 8);

#define ASSERT(exp)                                     \
    do {                                                \
        if (exp) {                                      \
        } else {                                        \
            LOGE("assert : %s:%d", __FILE__, __LINE__); \
            DEBUG_BREAK;                                \
        }                                               \
    } while (0)

#endif