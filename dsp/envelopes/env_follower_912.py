"""
Geïsoleerde referentie-implementatie van de 912 Envelope Follower.
Contract: dsp/envelopes/env_follower_912_contract.md
"""
from __future__ import annotations
import math
from dataclasses import dataclass

class EnvFollower912Error(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code

@dataclass(frozen=True)
class EnvFollower912Output:
    envelope: float
    trigger: bool

def _validate_params(sample_rate_hz: float, attack_s: float, release_s: float, threshold: float) -> None:
    if not math.isfinite(sample_rate_hz) or sample_rate_hz <= 0.0:
        raise EnvFollower912Error("invalid_sample_rate", f"Ongeldige sample_rate_hz: {sample_rate_hz!r}")
    if not math.isfinite(attack_s) or attack_s < 0.0 or not math.isfinite(release_s) or release_s < 0.0:
        raise EnvFollower912Error("invalid_time", "Attack- en release-tijd moeten >= 0 en eindig zijn.")
    if not math.isfinite(threshold) or threshold < 0.0:
        raise EnvFollower912Error("invalid_parameter", f"Ongeldige threshold: {threshold!r}")

class EnvFollower912:
    def __init__(self, sample_rate_hz: float = 48000.0, attack_s: float = 0.005, release_s: float = 0.05, threshold: float = 0.25) -> None:
        _validate_params(sample_rate_hz, attack_s, release_s, threshold)
        self.sample_rate_hz = float(sample_rate_hz)
        self.attack_s = float(attack_s)
        self.release_s = float(release_s)
        self.threshold = float(threshold)
        self.env = 0.0

    def reset(self) -> None:
        self.env = 0.0

    def process_sample(self, x: float) -> EnvFollower912Output:
        _validate_params(self.sample_rate_hz, self.attack_s, self.release_s, self.threshold)
        if not math.isfinite(x):
            raise EnvFollower912Error("invalid_input", f"Ingangssample niet eindig: {x!r}")
        rect = abs(float(x))
        tau = self.attack_s if rect > self.env else self.release_s
        if tau <= 0.0:
            new_env = rect
        else:
            coeff = math.exp(-1.0 / (tau * self.sample_rate_hz))
            new_env = rect + (self.env - rect) * coeff
        if not math.isfinite(new_env):
            raise EnvFollower912Error("numeric_overflow", "Envelope-waarde liep over.")
        self.env = new_env
        return EnvFollower912Output(envelope=new_env, trigger=new_env >= self.threshold)
