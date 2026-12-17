#include "m55_984.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static int near(float a, float b) { return fabsf(a - b) < 1.0e-6f; }

int main(void) {
    m55_984_t mixer;
    const float input[M55_984_INPUTS] = { 0.25f, -0.5f, 0.75f, 1.0f };
    m55_984_init(&mixer);
    assert(near(m55_984_process_sample(&mixer, input), 1.5f));

    m55_984_set_channel(&mixer, 1u, 0.5f, true, true);
    assert(near(m55_984_process_sample(&mixer, input), 2.25f));

    m55_984_set_channel(&mixer, 2u, 0.0f, false, false);
    assert(near(m55_984_process_sample(&mixer, input), 1.5f));

    m55_984_set_channel(&mixer, 0u, 9.0f, false, true);
    assert(near(mixer.channel[0].level, 2.0f));
    assert(near(m55_984_process_sample(&mixer, input), 1.75f));

    m55_984_set_channel(&mixer, 0u, NAN, false, true);
    assert(near(mixer.channel[0].level, 0.0f));
    assert(near(m55_984_process_sample(&mixer, input), 1.25f));

    assert(near(m55_984_process_sample(NULL, input), 0.0f));
    assert(near(m55_984_process_sample(&mixer, NULL), 0.0f));
    puts("PASS: M55 984 mixer tests");
    return 0;
}
