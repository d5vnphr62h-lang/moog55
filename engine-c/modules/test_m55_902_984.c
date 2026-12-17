#include "m55_902.h"
#include "m55_984.h"
#include <assert.h>
#include <math.h>
static int near(float a, float b) { return fabsf(a - b) < 1.0e-6f; }
int main(void) {
    assert(near(m55_984_process_sample(0.1f, 0.2f, -0.3f, 0.4f), 0.4f));
    assert(near(m55_984_process_sample(NAN, 0.2f, 0.3f, 0.4f), 0.9f));
    assert(near(m55_902_gain(0.8f, 0.5f, 1.0f, 0.0f, false), 0.4f));
    assert(near(m55_902_gain(0.8f, 0.5f, 1.0f, 0.0f, true), 0.16f));
    assert(near(m55_902_gain(1.0f, 1.0f, 1.0f, 0.75f, false), 1.5f));
    assert(near(m55_902_gain(NAN, 1.0f, 1.0f, 0.0f, false), 0.0f));
    return 0;
}
