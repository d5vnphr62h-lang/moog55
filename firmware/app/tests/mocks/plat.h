#ifndef M55_TEST_PLAT_H
#define M55_TEST_PLAT_H
#include <stdint.h>
#define PLAT_STORE_MAX 4096u
int plat_store_size(uint32_t obj);
int plat_store_load(uint32_t obj, void *dst, uint32_t max);
int plat_store_save(uint32_t obj, const void *src, uint32_t len);
#endif
