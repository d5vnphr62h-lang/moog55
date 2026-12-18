/* The selected M55 renderer does not use limits.h constants.
 * Keep the target freestanding include path self-contained. */
#ifndef M55_FM1_LIMITS_H
#define M55_FM1_LIMITS_H
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__
#include_next <limits.h>
#endif
#endif
