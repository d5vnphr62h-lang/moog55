# One-time target build trigger

Retry the PI32v2 target package build after adding the app-local freestanding `math.h`, `limits.h` and `string.h` compatibility headers. This file is temporary and should be removed after the first successful target package attempt. The gated target job never flashes the FM-1.
