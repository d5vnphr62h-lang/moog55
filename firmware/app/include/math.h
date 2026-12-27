/* Freestanding target math header. On host and WebAssembly, expose the system
 * math declarations needed by fm1-base's simulator. Target DSP calls are mapped
 * by target_math.h for the native PI32v2 firmware build. */
#ifndef M55_FM1_MATH_H
#define M55_FM1_MATH_H
#if defined(__linux__) || defined(__APPLE__) || defined(__EMSCRIPTEN__)
#include_next <math.h>
#else
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
#endif
#endif
