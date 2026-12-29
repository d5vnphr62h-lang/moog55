#ifndef M55_PATCH_EDITOR_H
#define M55_PATCH_EDITOR_H

#include "m55_dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

#define M55_PATCH_EDITOR_AMOUNT_MIN (-1.0f)
#define M55_PATCH_EDITOR_AMOUNT_MAX ( 1.0f)
#define M55_PATCH_EDITOR_MAX_SOURCES M55_SRC_COUNT

typedef enum {
    M55_PATCH_EDIT_OK = 0,
    M55_PATCH_EDIT_INVALID_ARGUMENT,
    M55_PATCH_EDIT_INVALID_CABLE,
    M55_PATCH_EDIT_DUPLICATE,
    M55_PATCH_EDIT_FULL,
    M55_PATCH_EDIT_NOT_FOUND
} m55_patch_edit_result_t;

typedef struct {
    uint8_t src;
    uint8_t connected;
    uint8_t enabled;
    float amount;
} m55_patch_editor_source_option_t;

typedef struct {
    uint8_t dst;
    m55_sig_type_t sig_type;
    uint8_t candidate_count;
    m55_patch_editor_source_option_t candidates[M55_PATCH_EDITOR_MAX_SOURCES];
} m55_patch_editor_module_view_t;

typedef struct {
    /* Bit N represents source enum N. Dimensions are [signal type][destination]. */
    uint16_t legal_source_mask[M55_SIG_COUNT][M55_DST_COUNT];
    uint16_t connected_source_mask[M55_SIG_COUNT][M55_DST_COUNT];
} m55_patch_editor_matrix_view_t;

typedef struct {
    uint8_t slot_index;
    m55_cable_t cable;
} m55_patch_editor_cable_row_t;

typedef struct {
    uint8_t row_count;
    m55_patch_editor_cable_row_t rows[M55_MAX_CABLES];
} m55_patch_editor_cable_view_t;

/* Fixed-size projections for the FM-1 UI. No allocation, no derived/fixed
 * topology is inserted into the stored-cable list. */
m55_patch_edit_result_t m55_patch_editor_build_module_view(
    const m55_patch_t *patch, uint8_t dst, m55_sig_type_t sig_type,
    m55_patch_editor_module_view_t *view);
m55_patch_edit_result_t m55_patch_editor_build_matrix_view(
    const m55_patch_t *patch, m55_patch_editor_matrix_view_t *view);
m55_patch_edit_result_t m55_patch_editor_build_cable_view(
    const m55_patch_t *patch, m55_patch_editor_cable_view_t *view);

/* Bounded main-loop helpers. They operate on a caller-owned candidate,
 * allocate no memory, and leave the patch byte-for-byte unchanged on failure. */
m55_patch_edit_result_t m55_patch_editor_validate_cable(const m55_cable_t *cable);
m55_patch_edit_result_t m55_patch_editor_add_cable(m55_patch_t *patch, const m55_cable_t *cable);
m55_patch_edit_result_t m55_patch_editor_update_cable(m55_patch_t *patch, uint8_t index, float amount, bool enabled);
m55_patch_edit_result_t m55_patch_editor_remove_cable(m55_patch_t *patch, uint8_t index);

#ifdef __cplusplus
}
#endif
#endif
