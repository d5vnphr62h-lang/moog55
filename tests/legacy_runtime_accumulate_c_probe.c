#include "m55_legacy_adapter.h"
#include <stdio.h>

int main(void) {
    unsigned src, dst, type, enabled;
    float amount, source_sample, fm0, fm1, fm2;
    while (scanf("%u %u %u %f %u %f %f %f %f",
                 &src, &dst, &type, &amount, &enabled,
                 &source_sample, &fm0, &fm1, &fm2) == 9) {
        m55_patch_t patch = {0};
        m55_legacy_route_plan_t plan;
        m55_legacy_modulation_accumulator_t accumulator = {0};
        const float fm_index[3] = { fm0, fm1, fm2 };
        patch.cable_count = 1;
        patch.cables[0].src = (uint8_t)src;
        patch.cables[0].dst = (uint8_t)dst;
        patch.cables[0].sig_type = (m55_sig_type_t)type;
        patch.cables[0].amount = amount;
        patch.cables[0].enabled = enabled != 0u;
        if (!m55_legacy_adapter_build_plan(&patch, &plan)) return 2;
        const int ok = plan.active_count == 1u &&
            m55_legacy_adapter_accumulate(&plan.records[0], source_sample, fm_index, &accumulator);
        printf("%d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n",
               ok ? 1 : 0,
               (double)accumulator.cv_octaves[0], (double)accumulator.cv_octaves[1], (double)accumulator.cv_octaves[2],
               (double)accumulator.fm_hz[0], (double)accumulator.fm_hz[1], (double)accumulator.fm_hz[2],
               (double)accumulator.pwm_delta[0], (double)accumulator.pwm_delta[1], (double)accumulator.pwm_delta[2],
               (double)accumulator.cutoff_mod_octaves, (double)accumulator.gain_mod);
        /* LFO-rate modulation is emitted as a final trailing value for easy parsing. */
        /* The line above intentionally has a fixed accumulator field order. */
        /* Use a separate line field count below in the revised format. */
        printf(" %.9g\n", (double)accumulator.lfo_rate_mod_hz);
    }
    return ferror(stdin) ? 3 : 0;
}
