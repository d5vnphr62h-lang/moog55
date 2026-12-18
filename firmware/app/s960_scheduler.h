#ifndef M55_S960_SCHEDULER_H
#define M55_S960_SCHEDULER_H

#include <stdint.h>

/* Call after a wrap-safe due check. Preserve phase for small jitter, but
 * re-anchor after half a stage so a stalled main loop cannot burst stale steps. */
static inline uint32_t m55_s960_schedule_start(uint32_t now,
                                                uint32_t deadline,
                                                uint32_t duration)
{
    const uint32_t late = now - deadline;
    return late > duration / 2u ? now : deadline;
}

/* Firmware queues the note at dispatch time, not at its ideal deadline. */
static inline uint32_t m55_s960_gate_deadline(uint32_t dispatch_tick,
                                               uint32_t gate_ticks)
{
    return dispatch_tick + gate_ticks;
}

#endif
