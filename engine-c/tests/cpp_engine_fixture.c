#include "m55_dsp.h"

/* C owns the storage so no C++ atomic layout or alignment assumption is made. */
m55_engine_t *m55_test_engine_fixture(void) {
    static m55_engine_t engine;
    m55_engine_init(&engine, 48000.0f);
    return &engine;
}
