#ifndef M55_984_H
#define M55_984_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Four-input, unity-gain-by-default summing stage inspired by the Moog 984.
 * This is a deterministic digital module model, not a transistor-level clone.
 */
#define M55_984_INPUTS 4u

typedef struct {
    float level;       /* finite linear gain; 0..2 is the supported control range */
    bool inverted;     /* polarity inversion before summing */
    bool enabled;
} m55_984_channel_t;

typedef struct {
    m55_984_channel_t channel[M55_984_INPUTS];
} m55_984_t;

void m55_984_init(m55_984_t *mixer);
void m55_984_set_channel(m55_984_t *mixer, size_t channel,
                         float level, bool inverted, bool enabled);
/* Returns the linear sum. No clipping, normalization, allocation or I/O. */
float m55_984_process_sample(const m55_984_t *mixer,
                             const float input[M55_984_INPUTS]);

#ifdef __cplusplus
}
#endif
#endif
