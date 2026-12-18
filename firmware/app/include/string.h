/* Freestanding string helpers for the FM-1 target.
 * The BSP supplies memset/memcpy/memcmp; this header supplies the two
 * small string routines used by the selected M55 app/DSP sources. */
#ifndef M55_FM1_STRING_H
#define M55_FM1_STRING_H
#if defined(__linux__) || defined(__APPLE__)
#include_next <string.h>
#else
typedef __SIZE_TYPE__ size_t;
static inline char *strncpy(char *dst, const char *src, size_t n)
{
    size_t i = 0;
    while (i < n && src[i]) { dst[i] = src[i]; ++i; }
    while (i < n) dst[i++] = 0;
    return dst;
}
static inline int strcmp(const char *a, const char *b)
{
    while (*a && (unsigned char)*a == (unsigned char)*b) { ++a; ++b; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
#endif
#endif
