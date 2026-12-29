#include "m55_patch_editor.h"
#include <math.h>
#include <string.h>

m55_patch_edit_result_t m55_patch_editor_validate_cable(const m55_cable_t *cable)
{
    if (!cable) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    if (!m55_cable_compatible(cable->src, cable->dst, cable->sig_type))
        return M55_PATCH_EDIT_INVALID_CABLE;
    if (!isfinite(cable->amount) ||
        cable->amount < M55_PATCH_EDITOR_AMOUNT_MIN ||
        cable->amount > M55_PATCH_EDITOR_AMOUNT_MAX)
        return M55_PATCH_EDIT_INVALID_CABLE;
    return M55_PATCH_EDIT_OK;
}

static int same_tuple(const m55_cable_t *a, const m55_cable_t *b)
{
    return a->src == b->src && a->dst == b->dst && a->sig_type == b->sig_type;
}

m55_patch_edit_result_t m55_patch_editor_add_cable(m55_patch_t *patch, const m55_cable_t *cable)
{
    uint8_t i;
    m55_patch_t candidate;
    m55_patch_edit_result_t valid;

    if (!patch || !cable) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    valid = m55_patch_editor_validate_cable(cable);
    if (valid != M55_PATCH_EDIT_OK) return valid;
    if (patch->cable_count > M55_MAX_CABLES) return M55_PATCH_EDIT_INVALID_CABLE;

    candidate = *patch;
    for (i = 0u; i < candidate.cable_count; ++i) {
        if (same_tuple(&candidate.cables[i], cable)) {
            /* A typed endpoint tuple has one stored slot. Re-adding an
             * existing tuple is a duplicate, not an implicit overwrite. */
            return M55_PATCH_EDIT_DUPLICATE;
        }
    }
    if (candidate.cable_count >= M55_MAX_CABLES) return M55_PATCH_EDIT_FULL;
    candidate.cables[candidate.cable_count++] = *cable;
    *patch = candidate;
    return M55_PATCH_EDIT_OK;
}

m55_patch_edit_result_t m55_patch_editor_update_cable(m55_patch_t *patch, uint8_t index, float amount, bool enabled)
{
    m55_patch_t candidate;
    if (!patch) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    if (patch->cable_count > M55_MAX_CABLES || index >= patch->cable_count)
        return M55_PATCH_EDIT_NOT_FOUND;
    if (!isfinite(amount) || amount < M55_PATCH_EDITOR_AMOUNT_MIN ||
        amount > M55_PATCH_EDITOR_AMOUNT_MAX)
        return M55_PATCH_EDIT_INVALID_CABLE;

    candidate = *patch;
    candidate.cables[index].amount = amount;
    candidate.cables[index].enabled = enabled;
    if (m55_patch_editor_validate_cable(&candidate.cables[index]) != M55_PATCH_EDIT_OK)
        return M55_PATCH_EDIT_INVALID_CABLE;
    *patch = candidate;
    return M55_PATCH_EDIT_OK;
}

m55_patch_edit_result_t m55_patch_editor_remove_cable(m55_patch_t *patch, uint8_t index)
{
    m55_patch_t candidate;
    uint8_t i;
    if (!patch) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    if (patch->cable_count > M55_MAX_CABLES || index >= patch->cable_count)
        return M55_PATCH_EDIT_NOT_FOUND;
    candidate = *patch;
    for (i = index; i + 1u < candidate.cable_count; ++i)
        candidate.cables[i] = candidate.cables[i + 1u];
    --candidate.cable_count;
    memset(&candidate.cables[candidate.cable_count], 0, sizeof candidate.cables[0]);
    *patch = candidate;
    return M55_PATCH_EDIT_OK;
}
