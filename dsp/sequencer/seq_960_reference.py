"""
Geïsoleerde referentie-implementatie van de 960 Sequential Controller.

Contract: dsp/sequencer/seq_960_contract.md
Let op: Dit is een numeriek referentiemodel naast de C-engine,
zonder directe koppeling aan de productie-engine of module-adapters.
"""

from __future__ import annotations

import math
from dataclasses import dataclass
from enum import Enum


NUM_STAGES = 8


class Seq960Error(ValueError):
    """Basisfout voor ongeldige parameters of indices in `Seq960`."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class StageMode(Enum):
    """Stapmodus per stage (1..8)."""

    NORMAL = "normal"
    SKIP = "skip"
    STOP = "stop"


@dataclass(frozen=True)
class Seq960Output:
    """Uitgangswaarden voor één sample van de 960."""

    stage: int
    row_a: float
    row_b: float
    row_c: float
    trigger_pulse: bool
    running: bool


def _validate_stage(stage: int) -> None:
    if not isinstance(stage, int) or isinstance(stage, bool) or not (0 <= stage < NUM_STAGES):
        raise Seq960Error(
            "invalid_stage",
            f"stage moet een integer in [0, {NUM_STAGES - 1}] zijn, kreeg {stage!r}.",
        )


def _validate_cv(value: float) -> float:
    fval = float(value)
    if not math.isfinite(fval):
        raise Seq960Error(
            "invalid_cv_value",
            f"CV-waarde moet eindig zijn, kreeg {value!r}.",
        )
    return fval


def _validate_sample_rate(sample_rate_hz: float) -> float:
    fval = float(sample_rate_hz)
    if not math.isfinite(fval) or fval <= 0.0:
        raise Seq960Error(
            "invalid_sample_rate",
            f"sample_rate_hz moet positief en eindig zijn, kreeg {sample_rate_hz!r}.",
        )
    return fval


def _validate_clock_rate(clock_rate_hz: float) -> float:
    fval = float(clock_rate_hz)
    if not math.isfinite(fval) or fval < 0.0:
        raise Seq960Error(
            "invalid_clock_rate",
            f"clock_rate_hz moet eindig en >= 0 zijn, kreeg {clock_rate_hz!r}.",
        )
    return fval


class Seq960:
    """
    Discrete toestandsmachine voor de 960 Sequential Controller (8 stappen, 3 CV-rijen).
    """

    def __init__(
        self,
        sample_rate_hz: float = 48000.0,
        clock_rate_hz: float = 2.0,
    ) -> None:
        self.sample_rate_hz = _validate_sample_rate(sample_rate_hz)
        self.clock_rate_hz = _validate_clock_rate(clock_rate_hz)

        self.row_a = [0.0] * NUM_STAGES
        self.row_b = [0.0] * NUM_STAGES
        self.row_c = [0.0] * NUM_STAGES
        self.modes = [StageMode.NORMAL] * NUM_STAGES

        self.stage = 0
        self.running = False
        self._phase = 0.0

    def set_clock_rate(self, clock_rate_hz: float) -> None:
        """Werkt de interne klokfrequentie bij (in Hz)."""
        self.clock_rate_hz = _validate_clock_rate(clock_rate_hz)

    def set_stage_values(
        self,
        stage: int,
        *,
        row_a: float | None = None,
        row_b: float | None = None,
        row_c: float | None = None,
        mode: StageMode | None = None,
    ) -> None:
        """Stelt CV-waarden en/of modus atomisch in voor één specifieke stap."""
        _validate_stage(stage)

        # Eerst alle opgegeven velden valideren vóórdat de toestand wordt gewijzigd
        new_a = _validate_cv(row_a) if row_a is not None else self.row_a[stage]
        new_b = _validate_cv(row_b) if row_b is not None else self.row_b[stage]
        new_c = _validate_cv(row_c) if row_c is not None else self.row_c[stage]
        if mode is not None:
            if not isinstance(mode, StageMode):
                raise Seq960Error("invalid_mode", f"Onbekende StageMode: {mode!r}.")
            new_mode = mode
        else:
            new_mode = self.modes[stage]

        self.row_a[stage] = new_a
        self.row_b[stage] = new_b
        self.row_c[stage] = new_c
        self.modes[stage] = new_mode

    def start(self) -> None:
        """Start de interne klokloop vanaf de huidige stap."""
        self.running = True

    def stop(self) -> None:
        """Stopt de interne klokloop."""
        self.running = False

    def reset(self) -> None:
        """Zet stap, klokfase en loopstatus terug naar beginwaarden."""
        self.stage = 0
        self.running = False
        self._phase = 0.0

    def select_stage(self, stage: int) -> None:
        """Selecteert direct een stap (0..7) zonder de interne klokfase te resetten."""
        _validate_stage(stage)
        self.stage = stage

    def shift(self) -> bool:
        """
        Voert één `shift`-overgang uit volgens het contract.
        Retourneert True als er een actieve stapovergang plaatsvond (trigger_pulse),
        inclusief bij het activeren van een STOP-stap.
        """
        candidate = (self.stage + 1) % NUM_STAGES
        skipped = 0

        while self.modes[candidate] == StageMode.SKIP and skipped < NUM_STAGES:
            candidate = (candidate + 1) % NUM_STAGES
            skipped += 1

        # Alle 8 stappen staan op SKIP: voorkom oneindige lus
        if skipped == NUM_STAGES:
            self.running = False
            return False

        self.stage = candidate
        if self.modes[candidate] == StageMode.STOP:
            self.running = False
            return True

        return True

    def process_sample(self, external_shift: bool = False) -> Seq960Output:
        """Verwerkt één sample en geeft de huidige CV- en triggeruitgangen terug."""
        trigger_pulse = False

        if external_shift:
            trigger_pulse = self.shift() or trigger_pulse

        if self.running and self.clock_rate_hz > 0.0:
            next_phase = self._phase + self.clock_rate_hz / self.sample_rate_hz
            # A mathematically integral cycle can round to 0.9999999999999999
            # after repeated binary floating-point additions. Treat only a
            # four-ULP boundary miss as the intended crossing.
            if next_phase >= 1.0 or 1.0 - next_phase <= 4.0 * math.ulp(1.0):
                self._phase = (
                    next_phase - math.floor(next_phase)
                    if next_phase >= 1.0
                    else 0.0
                )
                trigger_pulse = self.shift() or trigger_pulse
            else:
                self._phase = next_phase

        s = self.stage
        return Seq960Output(
            stage=s,
            row_a=self.row_a[s],
            row_b=self.row_b[s],
            row_c=self.row_c[s],
            trigger_pulse=trigger_pulse,
            running=self.running,
        )
