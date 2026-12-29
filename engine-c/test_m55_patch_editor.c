#include "m55_patch_editor.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static m55_cable_t cable(uint8_t src, uint8_t dst, m55_sig_type_t type, float amount)
{
    m55_cable_t c;
    c.src = src; c.dst = dst; c.sig_type = type; c.amount = amount; c.enabled = true;
    return c;
}

int main(void)
{
    m55_patch_t p;
    m55_patch_t before;
    m55_cable_t c;
    unsigned i;

    memset(&p, 0, sizeof p);
    c = cable(M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f);
    assert(m55_patch_editor_validate_cable(&c) == M55_PATCH_EDIT_OK);
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_OK);
    assert(p.cable_count == 1u && p.cables[0].amount == 0.5f);

    /* All three projections are fixed-size views of the same stored patch. */
    {
        m55_patch_editor_module_view_t module;
        m55_patch_editor_matrix_view_t matrix;
        m55_patch_editor_cable_view_t cables;
        uint8_t found = 0u;
        assert(m55_patch_editor_build_module_view(&p, M55_DST_VCF_CUTOFF,
            M55_SIG_CV, &module) == M55_PATCH_EDIT_OK);
        for (i = 0u; i < module.candidate_count; ++i) {
            if (module.candidates[i].src == M55_SRC_EG1_OUT) {
                found = 1u;
                assert(module.candidates[i].connected == 1u);
                assert(module.candidates[i].enabled == 1u);
                assert(module.candidates[i].amount == 0.5f);
            }
        }
        assert(found == 1u);
        assert(m55_patch_editor_build_matrix_view(&p, &matrix) == M55_PATCH_EDIT_OK);
        assert((matrix.legal_source_mask[M55_SIG_CV][M55_DST_VCF_CUTOFF] &
            (uint16_t)(1u << M55_SRC_EG1_OUT)) != 0u);
        assert((matrix.connected_source_mask[M55_SIG_CV][M55_DST_VCF_CUTOFF] &
            (uint16_t)(1u << M55_SRC_EG1_OUT)) != 0u);
        assert(m55_patch_editor_build_cable_view(&p, &cables) == M55_PATCH_EDIT_OK);
        assert(cables.row_count == 1u);
        assert(cables.rows[0].slot_index == 0u);
        assert(cables.rows[0].cable.src == M55_SRC_EG1_OUT);
    }

    /* Same endpoints with a different legal signal type are distinct typed
     * tuples and may coexist; the editor must display the signal type. */
    {
        m55_cable_t gate = cable(M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_GATE, 0.2f);
        m55_cable_t cv = cable(M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.3f);
        m55_patch_t typed;
        memset(&typed, 0, sizeof typed);
        assert(m55_patch_editor_add_cable(&typed, &gate) == M55_PATCH_EDIT_OK);
        assert(m55_patch_editor_add_cable(&typed, &cv) == M55_PATCH_EDIT_OK);
        assert(typed.cable_count == 2u);
        assert(typed.cables[0].sig_type != typed.cables[1].sig_type);
    }

    before = p;
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_DUPLICATE);
    assert(memcmp(&p, &before, sizeof p) == 0);

    c.amount = 1.01f;
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_INVALID_CABLE);
    assert(memcmp(&p, &before, sizeof p) == 0);
    c.amount = NAN;
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_INVALID_CABLE);
    assert(memcmp(&p, &before, sizeof p) == 0);
    c = cable(M55_SRC_EG1_OUT, M55_DST_VCO2_SYNC, M55_SIG_CV, 0.2f);
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_INVALID_CABLE);
    assert(memcmp(&p, &before, sizeof p) == 0);

    assert(m55_patch_editor_update_cable(&p, 0u, -1.0f, true) == M55_PATCH_EDIT_OK);
    assert(p.cables[0].amount == -1.0f);
    before = p;
    assert(m55_patch_editor_update_cable(&p, 0u, 1.1f, true) == M55_PATCH_EDIT_INVALID_CABLE);
    assert(memcmp(&p, &before, sizeof p) == 0);
    assert(m55_patch_editor_update_cable(&p, 4u, 0.0f, true) == M55_PATCH_EDIT_NOT_FOUND);
    assert(memcmp(&p, &before, sizeof p) == 0);

    assert(m55_patch_editor_update_cable(&p, 0u, 0.25f, false) == M55_PATCH_EDIT_OK);
    assert(!p.cables[0].enabled && p.cable_count == 1u);
    assert(m55_patch_editor_remove_cable(&p, 0u) == M55_PATCH_EDIT_OK);
    assert(p.cable_count == 0u);
    assert(m55_patch_editor_remove_cable(&p, 0u) == M55_PATCH_EDIT_NOT_FOUND);

    /* Capacity and byte-for-byte failure atomicity. */
    memset(&p, 0, sizeof p);
    for (i = 0u; i < M55_MAX_CABLES; ++i) {
        const uint8_t src = (uint8_t)(i % M55_SRC_COUNT);
        uint8_t dst;
        m55_sig_type_t sig;
        /* Use distinct known-compatible typed tuples. */
        static const uint8_t srcs[12] = {0,0,0,1,1,1,2,2,2,5,5,6};
        static const uint8_t dsts[12] = {1,3,5,1,3,5,1,3,5,1,3,5};
        static const m55_sig_type_t sigs[12] = {
            M55_SIG_AUDIO,M55_SIG_AUDIO,M55_SIG_AUDIO,
            M55_SIG_AUDIO,M55_SIG_AUDIO,M55_SIG_AUDIO,
            M55_SIG_AUDIO,M55_SIG_AUDIO,M55_SIG_AUDIO,
            M55_SIG_AUDIO,M55_SIG_AUDIO,M55_SIG_AUDIO
        };
        (void)src;
        dst = dsts[i]; sig = sigs[i];
        c = cable(srcs[i], dst, sig, 0.1f);
        assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_OK);
    }
    before = p;
    c = cable(M55_SRC_VCO1_OUT, M55_DST_VCO1_LIN_FM, M55_SIG_AUDIO, 0.1f);
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_DUPLICATE);
    assert(memcmp(&p, &before, sizeof p) == 0);
    c = cable(M55_SRC_LFO_OUT, M55_DST_VCO1_1V_OCT, M55_SIG_CV, 0.1f);
    assert(m55_patch_editor_add_cable(&p, &c) == M55_PATCH_EDIT_FULL);
    assert(memcmp(&p, &before, sizeof p) == 0);

    puts("M55 patch editor transaction tests: PASS");
    return 0;
}
