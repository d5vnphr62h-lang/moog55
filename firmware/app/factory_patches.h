#ifndef M55_FACTORY_PATCHES_H
#define M55_FACTORY_PATCHES_H
#include "m55_dsp.h"
#define M55_FACTORY_PATCH_COUNT 14u
#define M55_INIT_PATCH_INDEX 14u
#define M55_TOTAL_BUILTIN_PATCHES 15u
bool m55_factory_patch_get(unsigned index, m55_patch_t *out);
const char *m55_factory_patch_name(unsigned index);
#endif
