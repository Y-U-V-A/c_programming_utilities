#ifndef UTILS__H
#define UTILS__H

#include "defines.h"

/***
 *    ██    ██ ████████ ██ ██      ███████
 *    ██    ██    ██    ██ ██      ██
 *    ██    ██    ██    ██ ██      ███████
 *    ██    ██    ██    ██ ██           ██
 *     ██████     ██    ██ ███████ ███████
 *
 *
 */

void quick_sort(void* data, u64 size, u64 stride, int (*comp)(const void*, const void*));

#ifdef PLATFORM_WINDOWS
int random();
#else
long int random();
#endif


void random_seed(u32 seed);

#endif