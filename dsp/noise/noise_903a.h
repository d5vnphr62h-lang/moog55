#ifndef M55_DSP_NOISE_NOISE_903A_H
#define M55_DSP_NOISE_NOISE_903A_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct m55_noise_903a { uint32_t state; double b0,b1,b2; } m55_noise_903a_t;
void m55_noise_903a_init(m55_noise_903a_t*,uint32_t);
double m55_noise_903a_next_white(m55_noise_903a_t*);
double m55_noise_903a_next_pink(m55_noise_903a_t*);
#ifdef __cplusplus
}
#endif
#endif
