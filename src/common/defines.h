#ifndef DEFINES__H
#define DEFINES__H

/***
 *    ██████  ███████ ███████ ██ ███    ██ ███████ ███████
 *    ██   ██ ██      ██      ██ ████   ██ ██      ██
 *    ██   ██ █████   █████   ██ ██ ██  ██ █████   ███████
 *    ██   ██ ██      ██      ██ ██  ██ ██ ██           ██
 *    ██████  ███████ ██      ██ ██   ████ ███████ ███████
 *
 *
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef signed char i8;
typedef signed short i16;
typedef signed int i32;
typedef signed long long i64;

typedef float f32;
typedef double f64;

typedef _Bool bool;

#define TRUE 1
#define FALSE 0

#if defined(_WIN32) || defined(_WIN64)
#    define PLATFORM_WINDOWS
#elif defined(__linux__)
#    define PLATFORM_LINUX
#else
#    error "platform not supported"
#endif

#ifdef PLATFORM_WINDOWS
typedef struct _iobuf FILE;
#endif

#ifdef PLATFORM_LINUX
typedef struct _IO_FILE FILE;
#endif

#define INLINE __attribute__((always_inline)) static inline

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define PRINT_TIME(msg, seconds)                  \
    do {                                          \
        if (seconds < 60) {                       \
            LOGD(msg ":%lf secs", seconds);       \
        } else if (seconds < 3600) {              \
            LOGD(msg ":%lf mins", seconds / 60);  \
        } else {                                  \
            LOGD(msg ":%lf hrs", seconds / 3600); \
        }                                         \
    } while (0)

#define ALIGN(val,alignment) (((val)+((alignment)-1))&(~((alignment)-1)))

#define ALIGNMENT (sizeof(void*)*2)

#define IS_POWER_OF_2(val) ((val)!=0 && ((val) &((val)-1))==0)

#endif