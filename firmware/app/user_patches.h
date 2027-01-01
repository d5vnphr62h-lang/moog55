#ifndef M55_USER_PATCHES_H
#define M55_USER_PATCHES_H
#include <stdint.h>
#include "patch_state.h"
#define M55_USER_PATCH_COUNT 4u
/* Returns 1 when a valid saved slot was loaded, 0 when empty/invalid. */
int m55_user_patch_load(uint8_t slot, m55_saved_patch_t *out);
/* Returns 0 on durable A/B-store success; negative on invalid input or storage error. */
int m55_user_patch_save(uint8_t slot, const m55_saved_patch_t *patch);
#endif
