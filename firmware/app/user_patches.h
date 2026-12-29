#ifndef M55_USER_PATCHES_H
#define M55_USER_PATCHES_H
#include <stdint.h>
#include "patch_state.h"
#define M55_USER_PATCH_COUNT 4u
typedef enum { M55_USER_SLOT_EMPTY = 0, M55_USER_SLOT_VALID = 1, M55_USER_SLOT_CORRUPT = 2 } m55_user_slot_status_t;
m55_user_slot_status_t m55_user_patch_status(uint8_t slot);
/* Returns 1 when a valid saved slot was loaded, 0 when empty/invalid. */
int m55_user_patch_load(uint8_t slot, m55_saved_patch_t *out);
/* Returns 0 on durable A/B-store success; negative on invalid input or storage error. */
int m55_user_patch_save(uint8_t slot, const m55_saved_patch_t *patch);
#endif
