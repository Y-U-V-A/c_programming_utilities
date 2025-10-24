#ifndef ZSTRING__H
#define ZSTRING__H

#include "defines.h"

#define strcpy(dest, src) zstring_cpy(dest, src)
#define strncpy(dest, src, count) zstring_ncpy(dest, src, count)
#define strcat(dest, src) zstring_cat(dest, src)
#define strncat(dest, src, count) zstring_ncat(dest, src, count)
#define strlen(str) zstring_len(str)
#define strcmp(lhs, rhs) zstring_cmp(lhs, rhs)
#define strncmp(lhs, rhs, count) zstring_ncmp(lhs, rhs, count)

char* zstring_cpy(char* dest, char* src);

char* zstring_ncpy(char* dest, char* src, u64 count);

char* zstring_cat(char* dest, char* src);

char* zstring_ncat(char* dest, char* src, u64 count);

u64 zstring_len(char* str);

i32 zstring_cmp(char* lhs, char* rhs);

i32 zstring_ncmp(char* lhs, char* rhs, u64 count);

#endif