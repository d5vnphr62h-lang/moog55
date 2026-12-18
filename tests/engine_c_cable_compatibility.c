#include "m55_dsp.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    assert(m55_cable_compatible(M55_SRC_EG2_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_EG1_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(!m55_cable_compatible(M55_SRC_EG2_OUT, M55_DST_LFO_RATE, M55_SIG_AUDIO));
    puts("engine-c cable compatibility: EG1/EG2 CV -> LFO_RATE OK");
    return 0;
}
