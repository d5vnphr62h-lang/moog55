/* SPDX-License-Identifier: MPL-2.0
 * Hosted builds use the host limits. The PI32v2 compiler's freestanding
 * headers supply integer-width macros through its compiler runtime.
 */
#ifndef M55_FM1_LIMITS_H
#define M55_FM1_LIMITS_H
#ifdef PLAT_HOST
#include_next <limits.h>
#endif
#endif
