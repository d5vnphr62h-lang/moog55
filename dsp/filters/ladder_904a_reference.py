"""
Isolated numerical reference model for the four-stage 904A ladder filter.

Contract: dsp/filters/ladder_904a_contract.md

This model is a verification reference alongside the C engine. It has no
runtime dependency on the production engine or module adapters.
"""

from __future__ import annotations

import math


class Ladder904AError(ValueError):
    """Base error for invalid Ladder904A parameters or input samples."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


def _validate_parameters(
    sample_rate_hz: float,
    cutoff_hz: float,
    resonance_k: float,
) -> None:
    """Validate sample rate, cutoff frequency, and resonance."""
    if not math.isfinite(sample_rate_hz) or sample_rate_hz <= 0.0:
        raise Ladder904AError(
            "invalid_sample_rate",
            f"sample_rate_hz must be positive and finite, got {sample_rate_hz!r}.",
        )
    if (
        not math.isfinite(cutoff_hz)
        or cutoff_hz <= 0.0
        or cutoff_hz >= 0.5 * sample_rate_hz
    ):
        raise Ladder904AError(
            "invalid_cutoff",
            f"cutoff_hz must be in (0, {0.5 * sample_rate_hz}), got {cutoff_hz!r}.",
        )
    if not math.isfinite(resonance_k) or resonance_k < 0.0:
        raise Ladder904AError(
            "invalid_resonance",
            f"resonance_k must be finite and >= 0, got {resonance_k!r}.",
        )


class Ladder904A:
    """
    Four-stage nonlinear (tanh) transistor-ladder reference model.

    Continuous-time state equations:

        dy1/dt = wc * (tanh(x - k*y4) - tanh(y1))
        dy2/dt = wc * (tanh(y1) - tanh(y2))
        dy3/dt = wc * (tanh(y2) - tanh(y3))
        dy4/dt = wc * (tanh(y3) - tanh(y4))

    The discrete implementation uses explicit substep forward Euler
    integration. It is not RK4 or a zero-delay-feedback/TPT implementation.
    """

    def __init__(
        self,
        sample_rate_hz: float = 48000.0,
        cutoff_hz: float = 1000.0,
        resonance_k: float = 0.0,
        oversample: int = 4,
    ) -> None:
        if isinstance(oversample, bool) or not isinstance(oversample, int):
            raise ValueError("oversample must be an integer >= 1.")
        if oversample < 1:
            raise ValueError("oversample must be an integer >= 1.")
        _validate_parameters(sample_rate_hz, cutoff_hz, resonance_k)

        self.sample_rate_hz = float(sample_rate_hz)
        self.cutoff_hz = float(cutoff_hz)
        self.resonance_k = float(resonance_k)
        self.oversample = oversample
        self.state = [0.0, 0.0, 0.0, 0.0]

    def set_parameters(
        self,
        *,
        cutoff_hz: float | None = None,
        resonance_k: float | None = None,
    ) -> None:
        """Atomically update cutoff and/or resonance after full validation."""
        new_cutoff = self.cutoff_hz if cutoff_hz is None else cutoff_hz
        new_resonance = self.resonance_k if resonance_k is None else resonance_k
        _validate_parameters(self.sample_rate_hz, new_cutoff, new_resonance)
        self.cutoff_hz = float(new_cutoff)
        self.resonance_k = float(new_resonance)

    def reset(self) -> None:
        """Reset all four internal states to zero."""
        self.state = [0.0, 0.0, 0.0, 0.0]

    def process_sample(self, x: float) -> float:
        """Process one input sample using explicit substep forward Euler."""
        if not math.isfinite(x):
            raise Ladder904AError(
                "invalid_input",
                f"Input sample must be finite, got {x!r}.",
            )

        dt = 1.0 / (self.sample_rate_hz * self.oversample)
        omega_c = 2.0 * math.pi * self.cutoff_hz
        k = self.resonance_k
        y1, y2, y3, y4 = self.state

        for _ in range(self.oversample):
            t_in = math.tanh(x - k * y4)
            t1 = math.tanh(y1)
            t2 = math.tanh(y2)
            t3 = math.tanh(y3)
            t4 = math.tanh(y4)

            y1 += omega_c * (t_in - t1) * dt
            y2 += omega_c * (t1 - t2) * dt
            y3 += omega_c * (t2 - t3) * dt
            y4 += omega_c * (t3 - t4) * dt

        self.state = [y1, y2, y3, y4]
        return y4
