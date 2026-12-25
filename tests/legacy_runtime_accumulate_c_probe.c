#include "m55_legacy_adapter.h"
#include <stdio.h>

int main(void) {
    unsigned count;
    while (scanf("%u", &count) == 1) {
        m55_patch_t patch = {0};
        m55_legacy_route_plan_t plan;
        m55_legacy_modulation_accumulator_t accumulator = {0};
        float source_samples[M55_MAX_CABLES] = {0};
        float fm_indices[M55_MAX_CABLES][3] = {{0}};
        unsigned applied = 0;
        patch.cable_count = (uint8_t)count;
        for (unsigned i = 0; i < count; ++i) {
            unsigned src, dst, type, enabled;
            float amount, source_sample, fm0, fm1, fm2;
            if (scanf("%u %u %u %f %u %f %f %f %f",
                      &src, &dst, &type, &amount, &enabled,
                      &source_sample, &fm0, &fm1, &fm2) != 9) return 2;
            if (i < M55_MAX_CABLES) {
                patch.cables[i].src = (uint8_t)src;
                patch.cables[i].dst = (uint8_t)dst;
                patch.cables[i].sig_type = (m55_sig_type_t)type;
                patch.cables[i].amount = amount;
                patch.cables[i].enabled = enabled != 0u;
                source_samples[i] = source_sample;
                fm_indices[i][0] = fm0;
                fm_indices[i][1] = fm1;
                fm_indices[i][2] = fm2;
            }
        }
        if (!m55_legacy_adapter_build_plan(&patch, &plan)) return 3;
        for (uint8_t i = 0; i < plan.record_count; ++i) {
            if (plan.records[i].status == M55_LEGACY_ROUTE_ACTIVE &&
                m55_legacy_adapter_accumulate(&plan.records[i], source_samples[i],
                                              fm_indices[i], &accumulator)) ++applied;
        }
        printf("%u %u %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n",
               plan.active_count, applied,
               (double)accumulator.cv_octaves[0], (double)accumulator.cv_octaves[1], (double)accumulator.cv_octaves[2],
               (double)accumulator.fm_hz[0], (double)accumulator.fm_hz[1], (double)accumulator.fm_hz[2],
               (double)accumulator.pwm_delta[0], (double)accumulator.pwm_delta[1], (double)accumulator.pwm_delta[2],
               (double)accumulator.cutoff_mod_octaves, (double)accumulator.gain_mod,
               (double)accumulator.lfo_rate_mod_hz);
    }
    return ferror(stdin) ? 4 : 0;
}
