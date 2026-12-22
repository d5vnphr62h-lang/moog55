/**
 * @file inv_oct.h
 * @brief Isolated C99/C11 reference interface for inverse V/oct conversion.
 *
 * Contract: dsp/pitch/inv_oct_contract.md
 *
 * This is a pure mathematical function: it performs no hidden clipping and
 * has no dependency on the M55 production engine or 921A/921B adapters.
 */
#ifndef M55_DSP_PITCH_INV_OCT_H
#define M55_DSP_PITCH_INV_OCT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Status codes returned by m55_inv_oct(), matching the contract.
 */
typedef enum m55_inv_oct_status {
    M55_INV_OCT_OK = 0,
    M55_INV_OCT_ERR_INVALID_NUMERIC = 1,   /**< f_hz is NaN or +/-Infinity. */
    M55_INV_OCT_ERR_DOMAIN = 2,            /**< f_hz <= 0. */
    M55_INV_OCT_ERR_INVALID_SCALE = 3,     /**< Scale is <= 0 or non-finite. */
    M55_INV_OCT_ERR_INVALID_REFERENCE = 4, /**< Reference parameter is invalid. */
    M55_INV_OCT_ERR_NULL_POINTER = 5       /**< params or out_v is NULL. */
} m55_inv_oct_status_t;

/**
 * @brief Reference and scale parameters for V/oct conversion.
 *
 * Software-test reference only; not a historical factory calibration:
 * f_ref_hz = 440.0, v_ref_v = 0.0, volts_per_octave = 1.0.
 */
typedef struct m55_inv_oct_params {
    double f_ref_hz;
    double v_ref_v;
    double volts_per_octave;
} m55_inv_oct_params_t;

/**
 * @brief Calculate V(f) = v_ref_v + volts_per_octave * log2(f_hz / f_ref_hz).
 *
 * @param f_hz   Input frequency in Hz; must be finite and strictly positive.
 * @param params Reference and scale parameters; must not be NULL.
 * @param out_v  Output voltage in V; must not be NULL.
 *
 * @return M55_INV_OCT_OK on success, otherwise a specific error code.
 *
 * On failure, the implementation must leave *out_v unchanged.
 */
m55_inv_oct_status_t m55_inv_oct(
    double f_hz,
    const m55_inv_oct_params_t *params,
    double *out_v
);

#ifdef __cplusplus
}
#endif

#endif /* M55_DSP_PITCH_INV_OCT_H */
