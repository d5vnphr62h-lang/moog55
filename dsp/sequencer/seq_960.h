/*
 * @file seq_960.h
 * @brief Geïsoleerde C99/C11-referentie-implementatie van de 960 Sequential Controller.
 * Contract: dsp/sequencer/seq_960_contract.md
 * Let op: Dit is een numeriek referentiemodel naast de M55 productie-engine,
 * zonder directe koppeling aan de bestaande C-engine of module-adapters.
 */
#ifndef M55_DSP_SEQUENCER_SEQ_960_H
#define M55_DSP_SEQUENCER_SEQ_960_H
#ifdef __cplusplus
extern "C" {
#endif

#define M55_SEQ_960_NUM_STAGES 8

/*
 * @brief Foutcodes voor m55_seq_960_*(), overeenkomstig het contract.
 */
typedef enum m55_seq_960_status {
    M55_SEQ_960_OK = 0,
    M55_SEQ_960_ERR_INVALID_SAMPLE_RATE = 1,
    M55_SEQ_960_ERR_INVALID_CLOCK_RATE = 2,
    M55_SEQ_960_ERR_INVALID_STAGE = 3,
    M55_SEQ_960_ERR_INVALID_CV_VALUE = 4,
    M55_SEQ_960_ERR_INVALID_MODE = 5,
    M55_SEQ_960_ERR_NULL_POINTER = 6
} m55_seq_960_status_t;

/*
 * @brief Stapmodus per stage (1..8).
 */
typedef enum m55_seq_960_mode {
    M55_SEQ_960_MODE_NORMAL = 0,
    M55_SEQ_960_MODE_SKIP = 1,
    M55_SEQ_960_MODE_STOP = 2
} m55_seq_960_mode_t;

/*
 * @brief Uitgangswaarden voor één sample.
 */
typedef struct m55_seq_960_output {
    int stage;
    double row_a;
    double row_b;
    double row_c;
    int trigger_pulse;
    int running;
} m55_seq_960_output_t;

/*
 * @brief Toestand en parameters van de 960 Sequential Controller.
 */
typedef struct m55_seq_960 {
    double sample_rate_hz;
    double clock_rate_hz;
    double row_a[M55_SEQ_960_NUM_STAGES];
    double row_b[M55_SEQ_960_NUM_STAGES];
    double row_c[M55_SEQ_960_NUM_STAGES];
    m55_seq_960_mode_t modes[M55_SEQ_960_NUM_STAGES];
    int stage;
    int running;
    double phase;
} m55_seq_960_t;

m55_seq_960_status_t m55_seq_960_init(
    m55_seq_960_t *seq,
    double sample_rate_hz,
    double clock_rate_hz
);
m55_seq_960_status_t m55_seq_960_set_clock_rate(
    m55_seq_960_t *seq,
    double clock_rate_hz
);
m55_seq_960_status_t m55_seq_960_set_stage_values(
    m55_seq_960_t *seq,
    int stage,
    double row_a,
    double row_b,
    double row_c,
    m55_seq_960_mode_t mode
);
m55_seq_960_status_t m55_seq_960_start(m55_seq_960_t *seq);
m55_seq_960_status_t m55_seq_960_stop(m55_seq_960_t *seq);
m55_seq_960_status_t m55_seq_960_reset(m55_seq_960_t *seq);
m55_seq_960_status_t m55_seq_960_select_stage(m55_seq_960_t *seq, int stage);
m55_seq_960_status_t m55_seq_960_shift(m55_seq_960_t *seq, int *out_trigger);
m55_seq_960_status_t m55_seq_960_process_sample(
    m55_seq_960_t *seq,
    int external_shift,
    m55_seq_960_output_t *out
);

#ifdef __cplusplus
}
#endif
#endif /* M55_DSP_SEQUENCER_SEQ_960_H */
