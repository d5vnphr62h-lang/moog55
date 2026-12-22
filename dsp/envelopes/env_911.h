/*
 * @file env_911.h
 * @brief Geïsoleerde C99/C11-referentie-implementatie van de 911 Envelope Generator.
 * Contract: dsp/envelopes/env_911_contract.md
 * Let op: Dit is een numeriek referentiemodel naast de M55 productie-engine,
 * zonder directe koppeling aan de bestaande C-engine of module-adapters.
 */
#ifndef M55_DSP_ENVELOPES_ENV_911_H
#define M55_DSP_ENVELOPES_ENV_911_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * @brief Foutcodes voor m55_env_911_*(), overeenkomstig het contract.
 */
typedef enum m55_env_911_status {
    M55_ENV_911_OK = 0,
    M55_ENV_911_ERR_INVALID_SAMPLE_RATE = 1, /* sample_rate_hz <= 0 of niet-eindig */
    M55_ENV_911_ERR_INVALID_TIME = 2,        /* T1/T2/T3 < 0 of niet-eindig */
    M55_ENV_911_ERR_INVALID_SUSTAIN = 3,     /* sustain_level niet in [0, 1] */
    M55_ENV_911_ERR_NULL_POINTER = 4         /* pointer-argument is NULL */
} m55_env_911_status_t;

/*
 * @brief Expliciete toestanden van de 911-envelopegenerator.
 */
typedef enum m55_env_911_stage {
    M55_ENV_911_STAGE_IDLE = 0,
    M55_ENV_911_STAGE_ATTACK = 1,
    M55_ENV_911_STAGE_DECAY = 2,
    M55_ENV_911_STAGE_SUSTAIN = 3,
    M55_ENV_911_STAGE_RELEASE = 4
} m55_env_911_stage_t;

/*
 * @brief Toestand en parameters van de 911-envelopegenerator.
 */
typedef struct m55_env_911 {
    double sample_rate_hz;
    double attack_time_s;
    double decay_time_s;
    double sustain_level;
    double release_time_s;
    m55_env_911_stage_t stage;
    double output;
    int gate_high;
} m55_env_911_t;

m55_env_911_status_t m55_env_911_init(
    m55_env_911_t *env,
    double sample_rate_hz,
    double attack_time_s,
    double decay_time_s,
    double sustain_level,
    double release_time_s
);

m55_env_911_status_t m55_env_911_set_parameters(
    m55_env_911_t *env,
    double attack_time_s,
    double decay_time_s,
    double sustain_level,
    double release_time_s
);

m55_env_911_status_t m55_env_911_reset(m55_env_911_t *env);
m55_env_911_status_t m55_env_911_gate_on(m55_env_911_t *env);
m55_env_911_status_t m55_env_911_gate_off(m55_env_911_t *env);

m55_env_911_status_t m55_env_911_process_sample(
    m55_env_911_t *env,
    double *out_y
);

#ifdef __cplusplus
}
#endif

#endif /* M55_DSP_ENVELOPES_ENV_911_H */
