#include "m55_902.h"
#include <math.h>
float m55_902_gain(float base_gain, float envelope, float velocity, float modulation, bool exponential) {
    float gain = base_gain * envelope * velocity + modulation;
    if (!isfinite(gain)) gain = 0.0f;
    if (gain < 0.0f) gain = 0.0f;
    if (gain > 1.5f) gain = 1.5f;
    if (exponential) gain *= gain;
    return isfinite(gain) ? gain : 0.0f;
}
