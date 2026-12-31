#ifndef M55_PATCH_STATE_H
#define M55_PATCH_STATE_H

#include <stdint.h>
#include <stdbool.h>
#include "m55_dsp.h"

#define M55_SEQ_PATTERN_COUNT 16u
#define M55_SEQ_STEP_COUNT 16u

enum { M55_RATE_1_8 = 0, M55_RATE_1_16 = 1, M55_RATE_1_32 = 2 };
enum { M55_SEQ_PATTERN = 0, M55_SEQ_960 = 1 };
enum {
    M55_ARP_UP, M55_ARP_DOWN, M55_ARP_INCL, M55_ARP_EXCL,
    M55_ARP_RAND, M55_ARP_ORDER, M55_ARP_REPEAT, M55_ARP_MODE_COUNT
};

typedef struct {
    uint8_t note;
    uint8_t gate;
    uint8_t accent; /* Schema 5: 0 = normal; 1..127 = literal MIDI velocity. */
} m55_seq_step_t;

/* A zero accent uses the sequencer's normal velocity; nonzero values are
 * literal MIDI velocities. Legacy boolean records are migrated by the loader. */
static inline uint8_t m55_seq_step_velocity(uint8_t accent)
{
    return accent ? accent : 90u;
}

typedef struct {
    uint8_t length;
    m55_seq_step_t steps[M55_SEQ_STEP_COUNT];
} m55_seq_pattern_t;

typedef struct {
    uint16_t bpm;
    uint8_t rate;
    uint8_t gate_percent;
    uint8_t swing_percent;
    uint8_t pattern;
    uint8_t kind;
    m55_seq_pattern_t patterns[M55_SEQ_PATTERN_COUNT];
} m55_seq_config_t;

typedef struct {
    uint8_t mode;
    uint8_t octaves;
    uint8_t rate;
    uint8_t gate_percent;
    uint8_t swing_percent;
    uint16_t bpm;
    uint8_t latch;
} m55_arp_config_t;

typedef struct {
    float rows[3][8];
    float ranges[3];
    uint8_t stage[8]; /* 0 NORMAL, 1 SKIP, 2 STOP, 3 REST (clock-preserving) */
    uint8_t chain;
    float clock;
    float gate;
    uint8_t root;
    uint8_t row3_time;
} m55_s960_config_t;

typedef struct {
    float drive;
    float delay_mix;
    float delay_time;
    float delay_feedback;
    float reverb_mix;
    float reverb_decay;
} m55_fx_config_t;

typedef struct {
    m55_seq_config_t seq;
    m55_arp_config_t arp;
    m55_s960_config_t s960;
    m55_fx_config_t fx;
} m55_patch_aux_t;

typedef struct {
    m55_patch_t dsp;
    m55_patch_aux_t aux;
} m55_saved_patch_t;

#endif
