#ifndef M55_902_H
#define M55_902_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
/* 902 gain law. Modulation is added after baseGain * envelope * velocity. */
float m55_902_gain(float base_gain, float envelope, float velocity, float modulation, bool exponential);
#ifdef __cplusplus
}
#endif
#endif
