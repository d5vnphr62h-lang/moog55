/* Freestanding string primitives for the FM-1 target.
 * The host simulator uses the system header; the device has no hosted libc headers. */
#ifndef M55_FM1_STRING_H
#define M55_FM1_STRING_H
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__
#include_next <string.h>
#else
typedef __SIZE_TYPE__ size_t;
static inline void *memset(void *dst, int value, size_t n)
{
    unsigned char *p = (unsigned char *)dst;
    while (n--) *p++ = (unsigned char)value;
    return dst;
}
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
