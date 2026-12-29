"""
Geïsoleerde referentie-implementatie van de 911 Envelope Generator.

Contract: dsp/envelopes/env_911_contract.md
Let op: Dit is een numeriek referentiemodel naast de C-engine,
zonder directe koppeling aan de productie-engine of module-adapters.
"""

from __future__ import annotations

import math
from enum import Enum


class Env911Error(ValueError):
    """Basisfout voor ongeldige parameters in `Env911`."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class Env911Stage(Enum):
    """Expliciete toestanden van de 911-envelopegenerator."""

    IDLE = "idle"
    ATTACK = "attack"
    DECAY = "decay"
    SUSTAIN = "sustain"
    RELEASE = "release"


def _validate_parameters(
    sample_rate_hz: float,
    attack_time_s: float,
    decay_time_s: float,
    sustain_level: float,
    release_time_s: float,
) -> None:
    """Valideert sample-rate, fasetijden en sustain-niveau."""
    if not math.isfinite(sample_rate_hz) or sample_rate_hz <= 0.0:
        raise Env911Error(
            "invalid_sample_rate",
            f"sample_rate_hz moet positief en eindig zijn, kreeg {sample_rate_hz!r}.",
        )
    for name, value in (
        ("attack_time_s", attack_time_s),
        ("decay_time_s", decay_time_s),
        ("release_time_s", release_time_s),
    ):
        if not math.isfinite(value) or value < 0.0:
            raise Env911Error(
                "invalid_time",
                f"{name} moet eindig en >= 0 zijn, kreeg {value!r}.",
            )
    if not math.isfinite(sustain_level) or sustain_level < 0.0 or sustain_level > 1.0:
        raise Env911Error(
            "invalid_sustain",
            f"sustain_level moet in [0, 1] liggen, kreeg {sustain_level!r}.",
        )


def _rc_coeff(time_s: float, sample_rate_hz: float, target_ratio: float) -> float:
    """
    Berekent de discrete RC-stapfactor voor eerste-orde overgang:
        y[n+1] = target + (y[n] - target) * coeff
    """
    if time_s <= 0.0:
        return 0.0
    # tau zo gekozen dat de curve na `time_s` tot het opgegeven doelniveau komt
    tau = time_s / math.log((1.0 + target_ratio) / target_ratio)
    dt = 1.0 / sample_rate_hz
    return math.exp(-dt / tau)


class Env911:
    """
    Eerste-orde RC-referentiemodel voor de 911 Envelope Generator (T1/T2/Esus/T3).
    """

    ATTACK_TARGET_RATIO = 0.3
    DECAY_RELEASE_TARGET_RATIO = 0.0001

    def __init__(
        self,
        sample_rate_hz: float = 48000.0,
        attack_time_s: float = 0.01,
        decay_time_s: float = 0.1,
        sustain_level: float = 0.7,
        release_time_s: float = 0.2,
    ) -> None:
        _validate_parameters(
            sample_rate_hz,
            attack_time_s,
            decay_time_s,
            sustain_level,
            release_time_s,
        )
        self.sample_rate_hz = float(sample_rate_hz)
        self.attack_time_s = float(attack_time_s)
        self.decay_time_s = float(decay_time_s)
        self.sustain_level = float(sustain_level)
        self.release_time_s = float(release_time_s)

        self.stage = Env911Stage.IDLE
        self.output = 0.0
        self._gate_high = False

    def set_parameters(
        self,
        *,
        attack_time_s: float | None = None,
        decay_time_s: float | None = None,
        sustain_level: float | None = None,
        release_time_s: float | None = None,
    ) -> None:
        """Werkt een of meer envelope-parameters bij met volledige validatie."""
        new_a = self.attack_time_s if attack_time_s is None else attack_time_s
        new_d = self.decay_time_s if decay_time_s is None else decay_time_s
        new_s = self.sustain_level if sustain_level is None else sustain_level
        new_r = self.release_time_s if release_time_s is None else release_time_s
        _validate_parameters(self.sample_rate_hz, new_a, new_d, new_s, new_r)
        self.attack_time_s = float(new_a)
        self.decay_time_s = float(new_d)
        self.sustain_level = float(new_s)
        self.release_time_s = float(new_r)

    def reset(self) -> None:
        """Zet de envelope terug naar IDLE met uitgang 0.0."""
        self.stage = Env911Stage.IDLE
        self.output = 0.0
        self._gate_high = False

    def gate_on(self) -> None:
        """Start of hertriggert de ATTACK-fase (analoog aan actieve S-trigger)."""
        self._gate_high = True
        self.stage = Env911Stage.ATTACK

    def gate_off(self) -> None:
        """Beëindigt de gate en gaat over naar RELEASE (indien actief)."""
        self._gate_high = False
        if self.stage != Env911Stage.IDLE:
            self.stage = Env911Stage.RELEASE

    def process_sample(self) -> float:
        """Berekent de volgende envelope-uitgangssample in [0.0, 1.0]."""
        if self.stage == Env911Stage.IDLE:
            self.output = 0.0
        elif self.stage == Env911Stage.ATTACK:
            if self.attack_time_s <= 0.0:
                self.output = 1.0
                self.stage = Env911Stage.DECAY
            else:
                target = 1.0 + self.ATTACK_TARGET_RATIO
                coeff = _rc_coeff(
                    self.attack_time_s, self.sample_rate_hz, self.ATTACK_TARGET_RATIO
                )
                self.output = target + (self.output - target) * coeff
                if self.output >= 1.0:
                    self.output = 1.0
                    self.stage = Env911Stage.DECAY
        elif self.stage == Env911Stage.DECAY:
            if self.decay_time_s <= 0.0:
                self.output = self.sustain_level
                self.stage = Env911Stage.SUSTAIN
            else:
                target = self.sustain_level - self.DECAY_RELEASE_TARGET_RATIO
                coeff = _rc_coeff(
                    self.decay_time_s,
                    self.sample_rate_hz,
                    self.DECAY_RELEASE_TARGET_RATIO,
                )
                self.output = target + (self.output - target) * coeff
                if self.output <= self.sustain_level:
                    self.output = self.sustain_level
                    self.stage = Env911Stage.SUSTAIN
        elif self.stage == Env911Stage.SUSTAIN:
            self.output = self.sustain_level
        elif self.stage == Env911Stage.RELEASE:
            if self.release_time_s <= 0.0:
                self.output = 0.0
                self.stage = Env911Stage.IDLE
            else:
                target = -self.DECAY_RELEASE_TARGET_RATIO
                coeff = _rc_coeff(
                    self.release_time_s,
                    self.sample_rate_hz,
                    self.DECAY_RELEASE_TARGET_RATIO,
                )
                self.output = target + (self.output - target) * coeff
                if self.output <= 0.0:
                    self.output = 0.0
                    self.stage = Env911Stage.IDLE

        return self.output
