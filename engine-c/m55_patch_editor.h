#ifndef M55_PATCH_EDITOR_H
#define M55_PATCH_EDITOR_H

#include "m55_dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

#define M55_PATCH_EDITOR_AMOUNT_MIN (-1.0f)
#define M55_PATCH_EDITOR_AMOUNT_MAX ( 1.0f)

typedef enum {
    M55_PATCH_EDIT_OK = 0,
    M55_PATCH_EDIT_INVALID_ARGUMENT,
    M55_PATCH_EDIT_INVALID_CABLE,
    M55_PATCH_EDIT_DUPLICATE,
    M55_PATCH_EDIT_FULL,
    M55_PATCH_EDIT_NOT_FOUND
} m55_patch_edit_result_t;

/* Bounded main-loop helpers. These functions never mutate the input patch on
 * failure. They are not audio-thread APIs and perform no allocation. */
m55_patch_edit_result_t m55_patch_editor_validate_cable(const m55_cable_t *cable);
m55_patch_edit_result_t m55_patch_editor_add_cable(m55_patch_t *patch, const m55_cable_t *cable);
m55_patch_edit_result_t m55_patch_editor_update_cable(m55_patch_t *patch, uint8_t index, float amount, bool enabled);
m55_patch_edit_result_t m55_patch_editor_remove_cable(m55_patch_t *patch, uint8_t index);

#ifdef __cplusplus
}
#endif
#endif
