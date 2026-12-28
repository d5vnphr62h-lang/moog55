#include "../s960_scheduler.h"
#include <assert.h>
#include <stdint.h>

int main(void)
{
    /* Exact deadline and ordinary sub-half-step jitter retain clock phase. */
    assert(m55_s960_schedule_start(1000u, 1000u, 100u) == 1000u);
    assert(m55_s960_schedule_start(1049u, 1000u, 100u) == 1000u);

    /* A delayed dispatch re-anchors rather than leaving an overdue next step. */
    assert(m55_s960_schedule_start(1051u, 1000u, 100u) == 1051u);
    assert(m55_s960_schedule_start(1150u, 1000u, 100u) == 1150u);

    /* Unsigned subtraction/addition preserve the intended wrap-safe behavior. */
    assert(m55_s960_schedule_start(10u, UINT32_MAX - 10u, 100u) == UINT32_MAX - 10u);
    assert(m55_s960_schedule_start(60u, UINT32_MAX - 10u, 100u) == 60u);
    assert(m55_s960_gate_deadline(UINT32_MAX - 10u, 20u) == 9u);

    return 0;
}
