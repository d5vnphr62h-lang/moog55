/* SPDX-License-Identifier: MPL-2.0
 * Freestanding string primitives for the FM-1 target.
 * Host builds deliberately use the compiler host's standard header.
 */
#ifndef M55_FM1_STRING_H
#define M55_FM1_STRING_H
#ifdef PLAT_HOST
#include_next <string.h>
#else
typedef __SIZE_TYPE__ size_t;
static inline void *memset(void *dst, int value, size_t n)
{
    unsigned char *p = (unsigned char *)dst;
    while (n--) *p++ = (unsigned char)value;
    return dst;
}
static inline void *memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    while (n--) *d++ = *s++;
    return dst;
}
static inline void *memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    if (d < s) { while (n--) *d++ = *s++; }
    else if (d > s) { d += n; s += n; while (n--) *--d = *--s; }
    return dst;
}
static inline int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;
    while (n--) { if (*x != *y) return (int)*x - (int)*y; ++x; ++y; }
    return 0;
}
static inline size_t strlen(const char *s)
{
    size_t n = 0; while (s[n]) ++n; return n;
}
static inline size_t strnlen(const char *s, size_t n)
{
    size_t i = 0; while (i < n && s[i]) ++i; return i;
}
static inline int strcmp(const char *a, const char *b)
{
    while (*a && (unsigned char)*a == (unsigned char)*b) { ++a; ++b; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
static inline int strncmp(const char *a, const char *b, size_t n)
{
    while (n && *a && (unsigned char)*a == (unsigned char)*b) { ++a; ++b; --n; }
    return n ? (int)(unsigned char)*a - (int)(unsigned char)*b : 0;
}
static inline char *strncpy(char *dst, const char *src, size_t n)
{
    size_t i = 0;
    while (i < n && src[i]) { dst[i] = src[i]; ++i; }
    while (i < n) dst[i++] = 0;
    return dst;
}
#endif
#endif
