/*
 * @file seq_960.c
 * @brief Implementatie van de 960 Sequential Controller volgens
 * dsp/sequencer/seq_960_contract.md.
 */
#include "seq_960.h"

#include <float.h>
#include <math.h>
#include <stddef.h>

static int is_valid_stage(int stage) {
    return stage >= 0 && stage < M55_SEQ_960_NUM_STAGES;
}

static int is_valid_mode(m55_seq_960_mode_t mode) {
    return mode == M55_SEQ_960_MODE_NORMAL ||
           mode == M55_SEQ_960_MODE_SKIP ||
           mode == M55_SEQ_960_MODE_STOP;
}

m55_seq_960_status_t m55_seq_960_init(
    m55_seq_960_t *seq,
    double sample_rate_hz,
    double clock_rate_hz
) {
    int i;

    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    if (!isfinite(sample_rate_hz) || sample_rate_hz <= 0.0) {
        return M55_SEQ_960_ERR_INVALID_SAMPLE_RATE;
    }
    if (!isfinite(clock_rate_hz) || clock_rate_hz < 0.0) {
        return M55_SEQ_960_ERR_INVALID_CLOCK_RATE;
    }

    seq->sample_rate_hz = sample_rate_hz;
    seq->clock_rate_hz = clock_rate_hz;
    for (i = 0; i < M55_SEQ_960_NUM_STAGES; ++i) {
        seq->row_a[i] = 0.0;
        seq->row_b[i] = 0.0;
        seq->row_c[i] = 0.0;
        seq->modes[i] = M55_SEQ_960_MODE_NORMAL;
    }
    seq->stage = 0;
    seq->running = 0;
    seq->phase = 0.0;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_set_clock_rate(
    m55_seq_960_t *seq,
    double clock_rate_hz
) {
    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    if (!isfinite(clock_rate_hz) || clock_rate_hz < 0.0) {
        return M55_SEQ_960_ERR_INVALID_CLOCK_RATE;
    }
    seq->clock_rate_hz = clock_rate_hz;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_set_stage_values(
    m55_seq_960_t *seq,
    int stage,
    double row_a,
    double row_b,
    double row_c,
    m55_seq_960_mode_t mode
) {
    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    if (!is_valid_stage(stage)) {
        return M55_SEQ_960_ERR_INVALID_STAGE;
    }
    if (!isfinite(row_a) || !isfinite(row_b) || !isfinite(row_c)) {
        return M55_SEQ_960_ERR_INVALID_CV_VALUE;
    }
    if (!is_valid_mode(mode)) {
        return M55_SEQ_960_ERR_INVALID_MODE;
    }

    seq->row_a[stage] = row_a;
    seq->row_b[stage] = row_b;
    seq->row_c[stage] = row_c;
    seq->modes[stage] = mode;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_start(m55_seq_960_t *seq) {
    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    seq->running = 1;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_stop(m55_seq_960_t *seq) {
    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    seq->running = 0;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_reset(m55_seq_960_t *seq) {
    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    seq->stage = 0;
    seq->running = 0;
    seq->phase = 0.0;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_select_stage(m55_seq_960_t *seq, int stage) {
    if (seq == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }
    if (!is_valid_stage(stage)) {
        return M55_SEQ_960_ERR_INVALID_STAGE;
    }
    seq->stage = stage;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_shift(m55_seq_960_t *seq, int *out_trigger) {
    int candidate;
    int skipped = 0;

    if (seq == NULL || out_trigger == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }

    candidate = (seq->stage + 1) % M55_SEQ_960_NUM_STAGES;
    while (seq->modes[candidate] == M55_SEQ_960_MODE_SKIP &&
           skipped < M55_SEQ_960_NUM_STAGES) {
        candidate = (candidate + 1) % M55_SEQ_960_NUM_STAGES;
        skipped++;
    }

    if (skipped == M55_SEQ_960_NUM_STAGES) {
        seq->running = 0;
        *out_trigger = 0;
        return M55_SEQ_960_OK;
    }

    seq->stage = candidate;
    if (seq->modes[candidate] == M55_SEQ_960_MODE_STOP) {
        seq->running = 0;
        *out_trigger = 1;
        return M55_SEQ_960_OK;
    }

    *out_trigger = 1;
    return M55_SEQ_960_OK;
}

m55_seq_960_status_t m55_seq_960_process_sample(
    m55_seq_960_t *seq,
    int external_shift,
    m55_seq_960_output_t *out
) {
    int trigger_pulse = 0;
    int trig = 0;
    m55_seq_960_status_t st;

    if (seq == NULL || out == NULL) {
        return M55_SEQ_960_ERR_NULL_POINTER;
    }

    if (external_shift) {
        st = m55_seq_960_shift(seq, &trig);
        if (st != M55_SEQ_960_OK) {
            return st;
        }
        if (trig) {
            trigger_pulse = 1;
        }
    }

    if (seq->running && seq->clock_rate_hz > 0.0) {
        const double next_phase =
            seq->phase + seq->clock_rate_hz / seq->sample_rate_hz;
        /* Match the Python reference: compensate a <=4-ULP boundary miss. */
        if (next_phase >= 1.0 ||
            1.0 - next_phase <= 4.0 * DBL_EPSILON) {
            seq->phase = next_phase >= 1.0
                ? next_phase - floor(next_phase)
                : 0.0;
            st = m55_seq_960_shift(seq, &trig);
            if (st != M55_SEQ_960_OK) {
                return st;
            }
            if (trig) {
                trigger_pulse = 1;
            }
        } else {
            seq->phase = next_phase;
        }
    }

    out->stage = seq->stage;
    out->row_a = seq->row_a[seq->stage];
    out->row_b = seq->row_b[seq->stage];
    out->row_c = seq->row_c[seq->stage];
    out->trigger_pulse = trigger_pulse;
    out->running = seq->running;
    return M55_SEQ_960_OK;
}
