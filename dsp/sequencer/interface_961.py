"""Isolated logical V-trigger/S-trigger interface reference."""
from __future__ import annotations

import math


class Interface961Error(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class Interface961:
    def __init__(self, threshold_v: float = 2.0, v_low: float = 0.0,
                 v_high: float = 5.0) -> None:
        if not all(math.isfinite(v) for v in (threshold_v, v_low, v_high)):
            raise Interface961Error("invalid_input", "Configuration values must be finite")
        if v_high <= v_low:
            raise Interface961Error("invalid_parameter", "v_high must be greater than v_low")
        self.threshold_v = float(threshold_v)
        self.v_low = float(v_low)
        self.v_high = float(v_high)

    def v_to_s(self, v_in: float) -> bool:
        if not math.isfinite(v_in):
            raise Interface961Error("invalid_input", f"Input is not finite: {v_in!r}")
        return v_in >= self.threshold_v

    def s_to_v(self, s_active: int | bool) -> float:
        return self.v_high if bool(s_active) else self.v_low
