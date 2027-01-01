#ifndef M55_FACTORY_AUX_H
#define M55_FACTORY_AUX_H
#include "patch_state.h"
#define M55_FACTORY_AUX_COUNT 13u /* 12 factory patches + separate INIT */
bool m55_factory_aux_get(unsigned index, m55_patch_aux_t *out);
#endif
