/*
 * @file env_911.c
 * @brief Implementatie van de 911 Envelope Generator volgens
 * dsp/envelopes/env_911_contract.md.
 */
#include "env_911.h"

#include <math.h>
#include <stddef.h>

#define M55_ENV_911_ATTACK_TARGET_RATIO 0.3
#define M55_ENV_911_DECAY_RELEASE_TARGET_RATIO 0.0001

static m55_env_911_status_t validate_parameters(
    double sample_rate_hz,
    double attack_time_s,
    double decay_time_s,
    double sustain_level,
    double release_time_s
) {
    if (!isfinite(sample_rate_hz) || sample_rate_hz <= 0.0) {
        return M55_ENV_911_ERR_INVALID_SAMPLE_RATE;
    }
    if (!isfinite(attack_time_s) || attack_time_s < 0.0 ||
        !isfinite(decay_time_s) || decay_time_s < 0.0 ||
        !isfinite(release_time_s) || release_time_s < 0.0) {
        return M55_ENV_911_ERR_INVALID_TIME;
    }
    if (!isfinite(sustain_level) ||
        sustain_level < 0.0 || sustain_level > 1.0) {
        return M55_ENV_911_ERR_INVALID_SUSTAIN;
    }
    return M55_ENV_911_OK;
}

static double rc_coeff(
    double time_s,
    double sample_rate_hz,
    double target_ratio
) {
    double tau;
    double dt;

    if (time_s <= 0.0) {
        return 0.0;
    }
    tau = time_s / log((1.0 + target_ratio) / target_ratio);
    dt = 1.0 / sample_rate_hz;
    return exp(-dt / tau);
}

m55_env_911_status_t m55_env_911_init(
    m55_env_911_t *env,
    double sample_rate_hz,
    double attack_time_s,
    double decay_time_s,
    double sustain_level,
    double release_time_s
) {
    m55_env_911_status_t st;

    if (env == NULL) {
        return M55_ENV_911_ERR_NULL_POINTER;
    }
    st = validate_parameters(
        sample_rate_hz,
        attack_time_s,
        decay_time_s,
        sustain_level,
        release_time_s
    );
    if (st != M55_ENV_911_OK) {
        return st;
    }

    env->sample_rate_hz = sample_rate_hz;
    env->attack_time_s = attack_time_s;
    env->decay_time_s = decay_time_s;
    env->sustain_level = sustain_level;
    env->release_time_s = release_time_s;
    env->stage = M55_ENV_911_STAGE_IDLE;
    env->output = 0.0;
    env->gate_high = 0;
    return M55_ENV_911_OK;
}

m55_env_911_status_t m55_env_911_set_parameters(
    m55_env_911_t *env,
    double attack_time_s,
    double decay_time_s,
    double sustain_level,
    double release_time_s
) {
    m55_env_911_status_t st;

    if (env == NULL) {
        return M55_ENV_911_ERR_NULL_POINTER;
    }
    st = validate_parameters(
        env->sample_rate_hz,
        attack_time_s,
        decay_time_s,
        sustain_level,
        release_time_s
    );
    if (st != M55_ENV_911_OK) {
        return st;
    }

    env->attack_time_s = attack_time_s;
    env->decay_time_s = decay_time_s;
    env->sustain_level = sustain_level;
    env->release_time_s = release_time_s;
    return M55_ENV_911_OK;
}

m55_env_911_status_t m55_env_911_reset(m55_env_911_t *env) {
    if (env == NULL) {
        return M55_ENV_911_ERR_NULL_POINTER;
    }
    env->stage = M55_ENV_911_STAGE_IDLE;
    env->output = 0.0;
    env->gate_high = 0;
    return M55_ENV_911_OK;
}

m55_env_911_status_t m55_env_911_gate_on(m55_env_911_t *env) {
    if (env == NULL) {
        return M55_ENV_911_ERR_NULL_POINTER;
    }
    env->gate_high = 1;
    env->stage = M55_ENV_911_STAGE_ATTACK;
    return M55_ENV_911_OK;
}

m55_env_911_status_t m55_env_911_gate_off(m55_env_911_t *env) {
    if (env == NULL) {
        return M55_ENV_911_ERR_NULL_POINTER;
    }
    env->gate_high = 0;
    if (env->stage != M55_ENV_911_STAGE_IDLE) {
        env->stage = M55_ENV_911_STAGE_RELEASE;
    }
    return M55_ENV_911_OK;
}

m55_env_911_status_t m55_env_911_process_sample(
    m55_env_911_t *env,
    double *out_y
) {
    if (env == NULL || out_y == NULL) {
        return M55_ENV_911_ERR_NULL_POINTER;
    }

    switch (env->stage) {
    case M55_ENV_911_STAGE_IDLE:
        env->output = 0.0;
        break;

    case M55_ENV_911_STAGE_ATTACK:
        if (env->attack_time_s <= 0.0) {
            env->output = 1.0;
            env->stage = M55_ENV_911_STAGE_DECAY;
        } else {
            const double target = 1.0 + M55_ENV_911_ATTACK_TARGET_RATIO;
            const double coeff = rc_coeff(
                env->attack_time_s,
                env->sample_rate_hz,
                M55_ENV_911_ATTACK_TARGET_RATIO
            );
            env->output = target + (env->output - target) * coeff;
            if (env->output >= 1.0) {
                env->output = 1.0;
                env->stage = M55_ENV_911_STAGE_DECAY;
            }
        }
        break;

    case M55_ENV_911_STAGE_DECAY:
        if (env->decay_time_s <= 0.0) {
            env->output = env->sustain_level;
            env->stage = M55_ENV_911_STAGE_SUSTAIN;
        } else {
            const double target =
                env->sustain_level - M55_ENV_911_DECAY_RELEASE_TARGET_RATIO;
            const double coeff = rc_coeff(
                env->decay_time_s,
                env->sample_rate_hz,
                M55_ENV_911_DECAY_RELEASE_TARGET_RATIO
            );
            env->output = target + (env->output - target) * coeff;
            if (env->output <= env->sustain_level) {
                env->output = env->sustain_level;
                env->stage = M55_ENV_911_STAGE_SUSTAIN;
            }
        }
        break;

    case M55_ENV_911_STAGE_SUSTAIN:
        env->output = env->sustain_level;
        break;

    case M55_ENV_911_STAGE_RELEASE:
        if (env->release_time_s <= 0.0) {
            env->output = 0.0;
            env->stage = M55_ENV_911_STAGE_IDLE;
        } else {
            const double target = -M55_ENV_911_DECAY_RELEASE_TARGET_RATIO;
            const double coeff = rc_coeff(
                env->release_time_s,
                env->sample_rate_hz,
                M55_ENV_911_DECAY_RELEASE_TARGET_RATIO
            );
            env->output = target + (env->output - target) * coeff;
            if (env->output <= 0.0) {
                env->output = 0.0;
                env->stage = M55_ENV_911_STAGE_IDLE;
            }
        }
        break;

    default:
        return M55_ENV_911_ERR_INVALID_TIME;
    }

    *out_y = env->output;
    return M55_ENV_911_OK;
}
