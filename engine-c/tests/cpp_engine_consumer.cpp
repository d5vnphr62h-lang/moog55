#include "m55_dsp.h"

extern "C" m55_engine_t *m55_test_engine_fixture(void);

int main() {
    m55_engine_t *engine = m55_test_engine_fixture();
    if (engine == nullptr) return 1;
    return (m55_engine_get_dropped_events(engine) == 0u &&
            m55_engine_get_dropped_patches(engine) == 0u) ? 0 : 1;
}
