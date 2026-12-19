#ifndef M55_921_H
#define M55_921_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Numeric values intentionally match m55_wave_t in m55_dsp.h. */
typedef enum {
    M55_921_SINE = 0,
    M55_921_TRIANGLE = 1,
    M55_921_SAW = 2,
    M55_921_PULSE = 3,
    M55_921_WAVE_COUNT = 4
} m55_921_wave_t;

/*
 * Stateless 921A/921B-inspired VCO waveform kernel.
 * Phase is expressed in cycles [0,1); phase_step is cycles/sample.
 * The caller owns and advances phase, allowing independent per-voice VCOs.
 * high_quality selects the existing four-sample BLEP/BLAMP correction path.
 */
float m55_921_process(float phase,
                      float phase_step,
                      uint8_t waveform,
                      float pulse_width,
                      bool high_quality);

#ifdef __cplusplus
}
#endif
#endif
