/**
 * @file test_ladder_904a.c
 * @brief Geïsoleerd C99/C11-testharnas voor dsp/filters/ladder_904a.c.
 *
 * Tests parameterfouten, pointerchecks, parameterupdates, reset, frequentierespons
 * en begrensde uitvoer bij hoge resonantie. Dit test alleen het referentiemodel.
 *
 * Build:
 * cc -std=c11 -Wall -Wextra -Werror -pedantic -Idsp/filters \
 *   dsp/filters/ladder_904a.c tests/filters/test_ladder_904a.c \
 *   -lm -o test_ladder_904a
 */
#include "ladder_904a.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static int g_failures = 0;

#define EXPECT_TRUE(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
        g_failures++; \
    } \
} while (0)

#define EXPECT_EQ_INT(actual, expected, msg) do { \
    int actual_value = (int)(actual); \
    int expected_value = (int)(expected); \
    if (actual_value != expected_value) { \
        fprintf(stderr, "FAIL [%s:%d]: %s (kreeg %d, verwacht %d)\n", \
                __FILE__, __LINE__, (msg), actual_value, expected_value); \
        g_failures++; \
    } \
} while (0)

static double measure_gain_db(
    m55_ladder_904a_t *flt,
    double freq_hz,
    double amp,
    int num_samples,
    int settle_samples
) {
    int n;
    int count = 0;
    double in_sq = 0.0;
    double out_sq = 0.0;
    double sr = flt->sample_rate_hz;

    EXPECT_EQ_INT(
        m55_ladder_904a_reset(flt),
        M55_LADDER_904A_OK,
        "reset in measure_gain_db"
    );

    for (n = 0; n < num_samples; ++n) {
        double x = amp * sin(2.0 * M_PI * freq_hz * (double)n / sr);
        double y = 0.0;
        m55_ladder_904a_status_t st =
            m55_ladder_904a_process_sample(flt, x, &y);

        EXPECT_EQ_INT(st, M55_LADDER_904A_OK,
                      "process_sample in measure_gain_db");

        if (n >= settle_samples) {
            in_sq += x * x;
            out_sq += y * y;
            count++;
        }
    }

    if (count == 0) {
        return NAN;
    }

    {
        double rms_in = sqrt(in_sq / (double)count);
        double rms_out = sqrt(out_sq / (double)count);
        double num = rms_out > 1e-18 ? rms_out : 1e-18;
        double den = rms_in > 1e-18 ? rms_in : 1e-18;
        return 20.0 * log10(num / den);
    }
}

static void test_invalid_parameters_and_nulls(void) {
    m55_ladder_904a_t flt;
    double y = 0.0;

    EXPECT_EQ_INT(
        m55_ladder_904a_init(NULL, 48000.0, 1000.0, 0.0, 4),
        M55_LADDER_904A_ERR_NULL_POINTER, "init NULL flt"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, 0.0, 0),
        M55_LADDER_904A_ERR_INVALID_OVERSAMPLE, "init oversample < 1"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 0.0, 1000.0, 0.0, 4),
        M55_LADDER_904A_ERR_INVALID_SAMPLE_RATE, "init sample_rate = 0"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 0.0, 0.0, 4),
        M55_LADDER_904A_ERR_INVALID_CUTOFF, "init cutoff = 0"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, -500.0, 0.0, 4),
        M55_LADDER_904A_ERR_INVALID_CUTOFF, "init negative cutoff"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 24000.0, 0.0, 4),
        M55_LADDER_904A_ERR_INVALID_CUTOFF, "init cutoff == Nyquist"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, NAN, 0.0, 4),
        M55_LADDER_904A_ERR_INVALID_CUTOFF, "init NaN cutoff"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, INFINITY, 0.0, 4),
        M55_LADDER_904A_ERR_INVALID_CUTOFF, "init +Inf cutoff"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, -0.5, 4),
        M55_LADDER_904A_ERR_INVALID_RESONANCE, "init negative resonance"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, NAN, 4),
        M55_LADDER_904A_ERR_INVALID_RESONANCE, "init NaN resonance"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, 0.0, 4),
        M55_LADDER_904A_OK, "valid init"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_process_sample(NULL, 0.0, &y),
        M55_LADDER_904A_ERR_NULL_POINTER, "process NULL flt"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_process_sample(&flt, 0.0, NULL),
        M55_LADDER_904A_ERR_NULL_POINTER, "process NULL out_y"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_reset(NULL),
        M55_LADDER_904A_ERR_NULL_POINTER, "reset NULL flt"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_set_parameters(NULL, 1000.0, 0.0),
        M55_LADDER_904A_ERR_NULL_POINTER, "set_parameters NULL flt"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_process_sample(&flt, NAN, &y),
        M55_LADDER_904A_ERR_INVALID_INPUT, "process NaN input"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_process_sample(&flt, -INFINITY, &y),
        M55_LADDER_904A_ERR_INVALID_INPUT, "process -Inf input"
    );
}

static void test_set_parameters_and_reset(void) {
    m55_ladder_904a_t flt;
    double y = 0.0;

    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, 0.5, 4),
        M55_LADDER_904A_OK, "init for set_parameters"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_set_parameters(&flt, 2000.0, 1.5),
        M55_LADDER_904A_OK, "valid set_parameters"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_set_parameters(&flt, -10.0, 1.5),
        M55_LADDER_904A_ERR_INVALID_CUTOFF, "invalid cutoff rejected"
    );
    EXPECT_TRUE(flt.cutoff_hz == 2000.0,
                "cutoff unchanged after failed update");
    EXPECT_TRUE(flt.resonance_k == 1.5,
                "resonance unchanged after failed update");

    EXPECT_EQ_INT(
        m55_ladder_904a_process_sample(&flt, 0.5, &y),
        M55_LADDER_904A_OK, "process nonzero sample"
    );
    EXPECT_TRUE(flt.state[0] != 0.0, "state updated after process");

    EXPECT_EQ_INT(
        m55_ladder_904a_reset(&flt),
        M55_LADDER_904A_OK, "reset ok"
    );
    EXPECT_TRUE(
        flt.state[0] == 0.0 && flt.state[1] == 0.0 &&
        flt.state[2] == 0.0 && flt.state[3] == 0.0,
        "all 4 states zero after reset"
    );
}

static void test_response(void) {
    m55_ladder_904a_t flt;
    m55_ladder_904a_t flt_k0;
    double g_pass, g_cut, g1, g2, slope, g_res, g_k0;

    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, 0.0, 4),
        M55_LADDER_904A_OK, "init passband"
    );
    g_pass = measure_gain_db(&flt, 50.0, 0.01, 8000, 4000);
    EXPECT_TRUE(fabs(g_pass - 0.0) <= 0.5,
                "passband gain near 0 dB");

    g_cut = measure_gain_db(&flt, 1000.0, 0.01, 8000, 4000);
    EXPECT_TRUE(fabs(g_cut - (-12.04)) <= 1.0,
                "cutoff gain near -12.04 dB");

    g1 = measure_gain_db(&flt, 4000.0, 0.01, 8000, 4000);
    g2 = measure_gain_db(&flt, 8000.0, 0.01, 8000, 4000);
    slope = g2 - g1;
    EXPECT_TRUE(fabs(slope - (-24.0)) <= 2.0,
                "stopband slope near -24 dB/oct");

    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, 2.5, 4),
        M55_LADDER_904A_OK, "init resonance"
    );
    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt_k0, 48000.0, 1000.0, 0.0, 4),
        M55_LADDER_904A_OK, "init k=0"
    );
    g_res = measure_gain_db(&flt, 1000.0, 0.01, 8000, 4000);
    g_k0 = measure_gain_db(&flt_k0, 1000.0, 0.01, 8000, 4000);
    EXPECT_TRUE((g_res - g_k0) >= 6.0,
                "resonance peak >= 6 dB above k=0");
}

static void test_stability_self_oscillation(void) {
    m55_ladder_904a_t flt;
    int n;

    EXPECT_EQ_INT(
        m55_ladder_904a_init(&flt, 48000.0, 1000.0, 4.2, 4),
        M55_LADDER_904A_OK, "init self-oscillation"
    );

    for (n = 0; n < 4800; ++n) {
        double x = (n == 0) ? 0.05 : 0.0;
        double y = 0.0;
        EXPECT_EQ_INT(
            m55_ladder_904a_process_sample(&flt, x, &y),
            M55_LADDER_904A_OK, "process stability"
        );
        EXPECT_TRUE(isfinite(y), "self-oscillation output finite");
        EXPECT_TRUE(fabs(y) <= 2.0,
                    "self-oscillation output bounded <= 2.0");
    }
}

int main(void) {
    test_invalid_parameters_and_nulls();
    test_set_parameters_and_reset();
    test_response();
    test_stability_self_oscillation();

    if (g_failures == 0) {
        printf("PASS: alle 904A C-tests geslaagd.\n");
        return EXIT_SUCCESS;
    }

    fprintf(stderr, "FAIL: %d test(s) mislukt.\n", g_failures);
    return EXIT_FAILURE;
}
