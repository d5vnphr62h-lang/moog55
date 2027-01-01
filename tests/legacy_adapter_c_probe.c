#include "m55_dsp.h"
#include <stdio.h>

int main(void) {
    unsigned src, dst, type;
    while (scanf("%u %u %u", &src, &dst, &type) == 3) {
        const int compatible = m55_cable_compatible((uint8_t)src, (uint8_t)dst,
                                                    (m55_sig_type_t)type);
        if (printf("%d\n", compatible ? 1 : 0) < 0) return 2;
    }
    return ferror(stdin) ? 3 : 0;
}
