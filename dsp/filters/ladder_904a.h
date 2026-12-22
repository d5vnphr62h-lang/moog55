/**
 * @file ladder_904a.h
 * @brief Geïsoleerde C99/C11-referentie-API voor het viertraps 904A-ladderfilter.
 *
 * Contract: dsp/filters/ladder_904a_contract.md
 *
 * Dit is een numeriek referentiemodel naast de M55-productie-engine.
 * Het heeft geen directe koppeling met de bestaande C-engine of module-adapters.
 */
#ifndef M55_DSP_FILTERS_LADDER_904A_H
#define M55_DSP_FILTERS_LADDER_904A_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Foutcodes voor m55_ladder_904a_*(), overeenkomstig het contract.
 */
typedef enum m55_ladder_904a_status {
    M55_LADDER_904A_OK = 0,
    M55_LADDER_904A_ERR_INVALID_SAMPLE_RATE = 1, /* sample_rate_hz <= 0 of niet-eindig */
    M55_LADDER_904A_ERR_INVALID_CUTOFF = 2,       /* cutoff_hz niet in (0, Nyquist) */
    M55_LADDER_904A_ERR_INVALID_RESONANCE = 3,    /* resonance_k < 0 of niet-eindig */
    M55_LADDER_904A_ERR_INVALID_OVERSAMPLE = 4,   /* oversample < 1 */
    M55_LADDER_904A_ERR_INVALID_INPUT = 5,        /* ingangssample niet-eindig */
    M55_LADDER_904A_ERR_NULL_POINTER = 6         /* pointer-argument is NULL */
} m55_ladder_904a_status_t;

/**
 * @brief Toestand en parameters van het viertraps niet-lineaire ladderfilter.
 */
typedef struct m55_ladder_904a {
    double sample_rate_hz;
    double cutoff_hz;
    double resonance_k;
    int oversample;
    double state[4];
} m55_ladder_904a_t;

/**
 * @brief Initialiseert een Ladder904A-instantie met volledige parametervalidatie.
 */
m55_ladder_904a_status_t m55_ladder_904a_init(
    m55_ladder_904a_t *flt,
    double sample_rate_hz,
    double cutoff_hz,
    double resonance_k,
    int oversample
);

/**
 * @brief Werkt cutoff-frequentie en resonantie bij met volledige validatie.
 */
m55_ladder_904a_status_t m55_ladder_904a_set_parameters(
    m55_ladder_904a_t *flt,
    double cutoff_hz,
    double resonance_k
);

/**
 * @brief Zet alle vier filtertoestanden terug op 0.0.
 */
m55_ladder_904a_status_t m55_ladder_904a_reset(m55_ladder_904a_t *flt);

/**
 * @brief Verwerkt één audiosample via substep Euler met tanh-saturatie.
 */
m55_ladder_904a_status_t m55_ladder_904a_process_sample(
    m55_ladder_904a_t *flt,
    double x,
    double *out_y
);

#ifdef __cplusplus
}
#endif

#endif /* M55_DSP_FILTERS_LADDER_904A_H */
