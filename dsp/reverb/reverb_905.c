#include "reverb_905.h"

#include <math.h>
#include <stddef.h>

int m55_reverb_905_init(m55_reverb_905_t *r, double *buf, int length, double feedback, double mix) {
    int i;
    if (r == NULL || buf == NULL || length < 1) {
        return -1;
    }
    if (!isfinite(feedback) || feedback < 0.0 || feedback >= 1.0 ||
        !isfinite(mix) || mix < 0.0 || mix > 1.0) {
        return -2;
    }
    r->buffer = buf;
    r->length = length;
    r->idx = 0;
    r->feedback = feedback;
    r->mix = mix;
    for (i = 0; i < length; ++i) {
        buf[i] = 0.0;
    }
    return 0;
}

int m55_reverb_905_process_sample(m55_reverb_905_t *r, double x, double *out_y) {
    double wet;
    if (r == NULL || out_y == NULL || !isfinite(x)) {
        return -1;
    }
    wet = r->buffer[r->idx];
    r->buffer[r->idx] = x + r->feedback * wet;
    r->idx = (r->idx + 1) % r->length;
    *out_y = (1.0 - r->mix) * x + r->mix * wet;
    return 0;
}
