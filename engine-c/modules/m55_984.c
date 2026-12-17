#include "m55_984.h"
#include <math.h>
float m55_984_process_sample(float in1, float in2, float in3, float in4) {
    float sum = 0.0f;
    if (isfinite(in1)) sum += in1;
    if (isfinite(in2)) sum += in2;
    if (isfinite(in3)) sum += in3;
    if (isfinite(in4)) sum += in4;
    return isfinite(sum) ? sum : 0.0f;
}
