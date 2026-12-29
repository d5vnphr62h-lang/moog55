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

m55_patch_edit_result_t m55_patch_editor_build_module_view(
    const m55_patch_t *patch, uint8_t dst, m55_sig_type_t sig_type,
    m55_patch_editor_module_view_t *view)
{
    uint8_t src;
    if (!patch || !view) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    if (patch->cable_count > M55_MAX_CABLES || dst >= M55_DST_COUNT ||
        sig_type < M55_SIG_AUDIO || sig_type >= M55_SIG_COUNT)
        return M55_PATCH_EDIT_INVALID_CABLE;

    memset(view, 0, sizeof *view);
    view->dst = dst;
    view->sig_type = sig_type;
    for (src = 0u; src < M55_SRC_COUNT; ++src) {
        m55_patch_editor_source_option_t *option;
        uint8_t i;
        if (!m55_cable_compatible(src, dst, sig_type)) continue;
        option = &view->candidates[view->candidate_count++];
        option->src = src;
        for (i = 0u; i < patch->cable_count; ++i) {
            const m55_cable_t *c = &patch->cables[i];
            if (c->src == src && c->dst == dst && c->sig_type == sig_type) {
                option->connected = 1u;
                option->enabled = c->enabled ? 1u : 0u;
                option->amount = c->amount;
                break;
            }
        }
    }
    return M55_PATCH_EDIT_OK;
}

m55_patch_edit_result_t m55_patch_editor_build_matrix_view(
    const m55_patch_t *patch, m55_patch_editor_matrix_view_t *view)
{
    uint8_t sig, dst, src, i;
    if (!patch || !view) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    if (patch->cable_count > M55_MAX_CABLES) return M55_PATCH_EDIT_INVALID_CABLE;
    memset(view, 0, sizeof *view);
    for (sig = 0u; sig < M55_SIG_COUNT; ++sig) {
        for (dst = 0u; dst < M55_DST_COUNT; ++dst) {
            for (src = 0u; src < M55_SRC_COUNT; ++src) {
                if (m55_cable_compatible(src, dst, (m55_sig_type_t)sig))
                    view->legal_source_mask[sig][dst] |= (uint16_t)(1u << src);
            }
        }
    }
    for (i = 0u; i < patch->cable_count; ++i) {
        const m55_cable_t *c = &patch->cables[i];
        if (c->enabled && m55_cable_compatible(c->src, c->dst, c->sig_type))
            view->connected_source_mask[c->sig_type][c->dst] |= (uint16_t)(1u << c->src);
    }
    return M55_PATCH_EDIT_OK;
}

m55_patch_edit_result_t m55_patch_editor_build_cable_view(
    const m55_patch_t *patch, m55_patch_editor_cable_view_t *view)
{
    uint8_t i;
    if (!patch || !view) return M55_PATCH_EDIT_INVALID_ARGUMENT;
    if (patch->cable_count > M55_MAX_CABLES) return M55_PATCH_EDIT_INVALID_CABLE;
    memset(view, 0, sizeof *view);
    view->row_count = patch->cable_count;
    for (i = 0u; i < patch->cable_count; ++i) {
        view->rows[i].slot_index = i;
        view->rows[i].cable = patch->cables[i];
    }
    return M55_PATCH_EDIT_OK;
}
