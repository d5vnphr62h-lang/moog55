/* Freestanding string helpers for the FM-1 target.
 * The pinned felucca-bsp provides memory primitives with 32-bit unsigned lengths.
 * Use private names for the two small string helpers to avoid Clang's built-in
 * strncpy/strcmp declarations in the freestanding PI32v2 compiler. */
#ifndef M55_FM1_STRING_H
#define M55_FM1_STRING_H
#if defined(__linux__) || defined(__APPLE__) || defined(__EMSCRIPTEN__)
#include_next <string.h>
#else
void *memset(void *dst, int value, unsigned n);
void *memcpy(void *dst, const void *src, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
static inline char *m55_target_strncpy(char *dst, const char *src, unsigned n)
{
    unsigned i = 0;
    while (i < n && src[i]) { dst[i] = src[i]; ++i; }
    while (i < n) dst[i++] = 0;
    return dst;
}
static inline int m55_target_strcmp(const char *a, const char *b)
{
    while (*a && (unsigned char)*a == (unsigned char)*b) { ++a; ++b; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
#define strncpy m55_target_strncpy
#define strcmp m55_target_strcmp
#endif
#endif
