#include "logger.h"
#include <stdio.h>
#include <stdarg.h>

/***
 *    ██       ██████   ██████   ██████  ███████ ██████
 *    ██      ██    ██ ██       ██       ██      ██   ██
 *    ██      ██    ██ ██   ███ ██   ███ █████   ██████
 *    ██      ██    ██ ██    ██ ██    ██ ██      ██   ██
 *    ███████  ██████   ██████   ██████  ███████ ██   ██
 *
 *
 */

void log_stdout(char* msg_fmt, ...) {
    va_list args;
    va_start(args, msg_fmt);
    vfprintf(stdout, msg_fmt, args);
    va_end(args);
}

void log_stderr(char* msg_fmt, ...) {
    va_list args;
    va_start(args, msg_fmt);
    vfprintf(stderr, msg_fmt, args);
    va_end(args);
}

void log_file(FILE* file, char* msg_fmt, ...) {
    va_list args;
    va_start(args, msg_fmt);
    vfprintf(file, msg_fmt, args);
    va_end(args);
}

u32 log_buffer(char*buffer,u32 buffer_size,char* msg_fmt, ...) {
    va_list args;
    va_start(args, msg_fmt);
    i32 written=vsnprintf(buffer,buffer_size, msg_fmt, args);
    va_end(args);
    return (u32)written;
}
