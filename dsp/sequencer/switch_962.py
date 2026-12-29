"""Isolated software reference for the 962 three-input sequential switch."""
from __future__ import annotations

import math


class Switch962Error(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class SequentialSwitch962:
    def __init__(self) -> None:
        self.index = 0

    @staticmethod
    def _validate_index(index: int) -> None:
        if not isinstance(index, int) or isinstance(index, bool) or index not in (0, 1, 2):
            raise Switch962Error("invalid_channel", f"Index must be 0, 1 or 2: {index!r}")

    def reset(self) -> None:
        self.index = 0

    def shift(self) -> int:
        self._validate_index(self.index)
        self.index = (self.index + 1) % 3
        return self.index

    def select(self, index: int) -> None:
        self._validate_index(index)
        self.index = index

    def process_sample(self, x0: float, x1: float, x2: float,
                       shift_trigger: bool = False) -> float:
        self._validate_index(self.index)
        if not all(math.isfinite(v) for v in (x0, x1, x2)):
            raise Switch962Error("invalid_input", "All input samples must be finite")
        if shift_trigger:
            self.shift()
        return (x0, x1, x2)[self.index]
