"""
Geïsoleerde referentie-implementatie van de 902 Voltage Controlled Amplifier.

Contract: dsp/vca/vca_902_contract.md
Let op: Dit is een numeriek referentiemodel naast de C-engine,
zonder directe koppeling aan de productie-engine of module-adapters.
"""

from __future__ import annotations

import math
from dataclasses import dataclass
from enum import Enum


class Vca902Error(ValueError):
    """Basisfout voor ongeldige parameters, invoer of overflow in `Vca902`."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class Vca902Mode(Enum):
    """Gain-karakteristiek van de 902 VCA."""

    LINEAR = "linear"
    EXPONENTIAL = "exponential"


@dataclass(frozen=True)
class Vca902Output:
    """Differentiële audio-uitgang van de 902."""

    out_1: float
    out_2: float
    gain: float


def _validate_finite(value: float, code: str, name: str) -> float:
    fval = float(value)
    if not math.isfinite(fval):
        raise Vca902Error(code, f"{name} moet eindig zijn, kreeg {value!r}.")
    return fval


def _validate_positive(value: float, code: str, name: str) -> float:
    fval = _validate_finite(value, code, name)
    if fval <= 0.0:
        raise Vca902Error(code, f"{name} moet strikt positief zijn, kreeg {value!r}.")
    return fval


class Vca902:
    """
    Referentiemodel voor de 902 Voltage Controlled Amplifier (lineair / exponentieel).
    """

    def __init__(
        self,
        *,
        mode: Vca902Mode = Vca902Mode.LINEAR,
        cv_max: float = 1.0,
        exp_dynamic_range_db: float = 80.0,
        initial_gain_offset: float = 0.0,
    ) -> None:
        if not isinstance(mode, Vca902Mode):
            raise Vca902Error("invalid_mode", f"Onbekende Vca902Mode: {mode!r}.")
        self.mode = mode
        self.cv_max = _validate_positive(cv_max, "invalid_parameter", "cv_max")
        self.exp_dynamic_range_db = _validate_positive(
            exp_dynamic_range_db, "invalid_parameter", "exp_dynamic_range_db"
        )
        self.initial_gain_offset = _validate_finite(
            initial_gain_offset, "invalid_parameter", "initial_gain_offset"
        )

    def set_mode(self, mode: Vca902Mode) -> None:
        if not isinstance(mode, Vca902Mode):
            raise Vca902Error("invalid_mode", f"Onbekende Vca902Mode: {mode!r}.")
        self.mode = mode

    def compute_gain(self, control_cv: float) -> float:
        """Berekent de versterkingsfactor G(V_c) met begrenzing op [0, cv_max]."""
        cv = _validate_finite(control_cv, "invalid_input", "control_cv")
        eff = cv + self.initial_gain_offset
        if not math.isfinite(eff):
            raise Vca902Error(
                "numeric_overflow",
                "Effectieve stuurspanning (control_cv + initial_gain_offset) liep over.",
            )
        if eff <= 0.0:
            return 0.0
        if eff >= self.cv_max:
            return 1.0

        norm = eff / self.cv_max
        if self.mode == Vca902Mode.LINEAR:
            return norm
        gain = math.pow(10.0, (self.exp_dynamic_range_db / 20.0) * (norm - 1.0))
        if not math.isfinite(gain):
            raise Vca902Error("numeric_overflow", "Exponentiële gain is niet eindig.")
        return gain

    def process_sample(
        self,
        signal_in_1: float,
        signal_in_2: float = 0.0,
        control_cv: float = 0.0,
    ) -> Vca902Output:
        """Verwerkt één differentiële audiosample met expliciete overflowcontrole."""
        x1 = _validate_finite(signal_in_1, "invalid_input", "signal_in_1")
        x2 = _validate_finite(signal_in_2, "invalid_input", "signal_in_2")
        diff = x1 - x2
        if not math.isfinite(diff):
            raise Vca902Error(
                "numeric_overflow",
                "Verschilsignaal (signal_in_1 - signal_in_2) liep over.",
            )
        gain = self.compute_gain(control_cv)
        y1 = gain * diff
        y2 = -y1
        if not math.isfinite(y1) or not math.isfinite(y2):
            raise Vca902Error("numeric_overflow", "Uitgangssignaal liep over.")
        return Vca902Output(out_1=y1, out_2=y2, gain=gain)
