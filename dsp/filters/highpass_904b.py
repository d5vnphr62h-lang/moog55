"""Isolated 904B high-pass reference model with transactional overflow checks."""
from __future__ import annotations

import math


class Highpass904BError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


def _validate_parameters(sample_rate_hz: float, cutoff_hz: float, oversample: int) -> None:
    if not math.isfinite(sample_rate_hz) or sample_rate_hz <= 0.0:
        raise Highpass904BError("invalid_sample_rate", f"Invalid sample rate: {sample_rate_hz!r}")
    if not math.isfinite(cutoff_hz) or cutoff_hz <= 0.0 or cutoff_hz >= 0.5 * sample_rate_hz:
        raise Highpass904BError("invalid_cutoff", f"Invalid cutoff: {cutoff_hz!r}")
    if not isinstance(oversample, int) or isinstance(oversample, bool) or oversample < 1:
        raise Highpass904BError("invalid_oversample", f"Invalid oversample: {oversample!r}")


class Highpass904B:
    def __init__(self, sample_rate_hz: float = 48000.0, cutoff_hz: float = 1000.0,
                 oversample: int = 4) -> None:
        _validate_parameters(sample_rate_hz, cutoff_hz, oversample)
        self.sample_rate_hz = float(sample_rate_hz)
        self.cutoff_hz = float(cutoff_hz)
        self.oversample = oversample
        self.state = [0.0, 0.0, 0.0, 0.0]

    def set_cutoff(self, cutoff_hz: float) -> None:
        _validate_parameters(self.sample_rate_hz, cutoff_hz, self.oversample)
        self.cutoff_hz = float(cutoff_hz)

    def reset(self) -> None:
        self.state = [0.0, 0.0, 0.0, 0.0]

    def process_sample(self, x: float) -> float:
        _validate_parameters(self.sample_rate_hz, self.cutoff_hz, self.oversample)
        if not math.isfinite(x):
            raise Highpass904BError("invalid_input", f"Input is not finite: {x!r}")
        rate_product = self.sample_rate_hz * self.oversample
        dt = 1.0 / rate_product if math.isfinite(rate_product) and rate_product > 0.0 else math.nan
        omega_c = 2.0 * math.pi * self.cutoff_hz
        alpha = omega_c * dt
        if not (math.isfinite(dt) and dt > 0.0 and math.isfinite(omega_c)
                and omega_c > 0.0 and math.isfinite(alpha) and alpha > 0.0):
            raise Highpass904BError("numeric_overflow", "Invalid dt/omega_c coefficient")
        s0, s1, s2, s3 = self.state
        if not all(math.isfinite(v) for v in (s0, s1, s2, s3)):
            raise Highpass904BError("numeric_overflow", "Stored filter state is not finite")
        y = 0.0
        for _ in range(self.oversample):
            y0 = x - s0
            if not math.isfinite(y0):
                raise Highpass904BError("numeric_overflow", "Stage 1 difference overflow")
            s0 += alpha * y0
            sig = math.tanh(y0)
            y1 = sig - s1
            if not math.isfinite(y1):
                raise Highpass904BError("numeric_overflow", "Stage 2 difference overflow")
            s1 += alpha * y1
            sig = math.tanh(y1)
            y2 = sig - s2
            if not math.isfinite(y2):
                raise Highpass904BError("numeric_overflow", "Stage 3 difference overflow")
            s2 += alpha * y2
            sig = math.tanh(y2)
            y3 = sig - s3
            if not math.isfinite(y3):
                raise Highpass904BError("numeric_overflow", "Stage 4 difference overflow")
            s3 += alpha * y3
            y = math.tanh(y3)
            if not all(math.isfinite(v) for v in (s0, s1, s2, s3, y)):
                raise Highpass904BError("numeric_overflow", "Internal state/output overflow")
        self.state = [s0, s1, s2, s3]
        return y
