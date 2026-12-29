"""
Geïsoleerde unit-tests voor `dsp/envelopes/env_911_reference.py`.

Onderzoekt expliciet:
  1. Parametervalidatie (NaN, +/-Infinity, negatieve tijden, sustain buiten [0, 1])
  2. Nulfasetijden (T1=0, T2=0, T3=0)
  3. Sustain-grenswaarden (0.0 en 1.0)
  4. Faseovergangstijden voor ATTACK (T1) en timing-audit van DECAY (T2) / RELEASE (T3)
  5. Retrigger tijdens ATTACK, DECAY en RELEASE (zonder sprong naar 0)
  6. Gate-off vanaf meerdere uitgangsniveaus (early_attack, mid_attack, mid_decay, sustain)
  7. Continuïteit van de uitgangssample binnen elke actieve fase
"""

from __future__ import annotations

import math
import unittest

from dsp.envelopes.env_911_reference import Env911, Env911Error, Env911Stage


def _run_until_stage(env: Env911, target_stage: Env911Stage, max_samples: int) -> int:
    """Draait de envelope totdat `target_stage` is bereikt en geeft het aantal samples terug."""
    for n in range(1, max_samples + 1):
        env.process_sample()
        if env.stage == target_stage:
            return n
    return -1


class TestEnv911(unittest.TestCase):
    """Validatie- en audit-tests voor het 911 RC-referentiemodel."""

    def test_invalid_parameters(self) -> None:
        cases = [
            ("zero_sr", {"sample_rate_hz": 0.0}, "invalid_sample_rate"),
            ("nan_sr", {"sample_rate_hz": math.nan}, "invalid_sample_rate"),
            ("inf_sr", {"sample_rate_hz": math.inf}, "invalid_sample_rate"),
            ("neg_attack", {"attack_time_s": -0.01}, "invalid_time"),
            ("nan_decay", {"decay_time_s": math.nan}, "invalid_time"),
            ("inf_release", {"release_time_s": math.inf}, "invalid_time"),
            ("sustain_low", {"sustain_level": -0.1}, "invalid_sustain"),
            ("sustain_high", {"sustain_level": 1.1}, "invalid_sustain"),
            ("sustain_nan", {"sustain_level": math.nan}, "invalid_sustain"),
        ]
        for name, kwargs, expected_code in cases:
            with self.subTest(case=name):
                with self.assertRaises(Env911Error) as ctx:
                    Env911(**kwargs)
                self.assertEqual(ctx.exception.code, expected_code)

    def test_zero_phase_times_jump_immediately(self) -> None:
        env = Env911(
            sample_rate_hz=48000.0,
            attack_time_s=0.0,
            decay_time_s=0.0,
            sustain_level=0.6,
            release_time_s=0.0,
        )
        env.gate_on()
        self.assertEqual(env.process_sample(), 1.0)
        self.assertEqual(env.stage, Env911Stage.DECAY)

        self.assertAlmostEqual(env.process_sample(), 0.6, places=12)
        self.assertEqual(env.stage, Env911Stage.SUSTAIN)

        env.gate_off()
        self.assertEqual(env.process_sample(), 0.0)
        self.assertEqual(env.stage, Env911Stage.IDLE)

    def test_sustain_boundary_values(self) -> None:
        sr = 48000.0
        for level in (0.0, 1.0):
            with self.subTest(sustain_level=level):
                env = Env911(
                    sample_rate_hz=sr,
                    attack_time_s=0.0,
                    decay_time_s=0.02,
                    sustain_level=level,
                    release_time_s=0.02,
                )
                env.gate_on()
                env.process_sample()  # jump to 1.0 -> DECAY
                n_sustain = _run_until_stage(env, Env911Stage.SUSTAIN, int(sr * 0.2))
                self.assertGreater(n_sustain, 0)
                self.assertAlmostEqual(env.output, level, places=12)

    def test_attack_timing_matches_t1(self) -> None:
        sr = 48000.0
        t1 = 0.010
        env = Env911(
            sample_rate_hz=sr,
            attack_time_s=t1,
            decay_time_s=0.1,
            sustain_level=0.7,
            release_time_s=0.2,
        )
        env.gate_on()
        samples = _run_until_stage(env, Env911Stage.DECAY, int(sr * 0.1))
        measured_s = samples / sr
        self.assertGreater(samples, 0)
        self.assertAlmostEqual(measured_s, t1, delta=0.001)

    def test_decay_and_release_timing_audit(self) -> None:
        """
        Audit van het huidige RC-gedrag: controleert alleen de bovengrens (<= T2/T3),
        niet exacte timingconformiteit.
        """
        sr = 48000.0
        t2 = 0.100
        t3 = 0.200
        env = Env911(
            sample_rate_hz=sr,
            attack_time_s=0.0,
            decay_time_s=t2,
            sustain_level=0.7,
            release_time_s=t3,
        )
        env.gate_on()
        env.process_sample()  # jump to 1.0 -> DECAY

        decay_samples = _run_until_stage(env, Env911Stage.SUSTAIN, int(sr * 0.5))
        measured_t2 = decay_samples / sr
        self.assertGreater(decay_samples, 0)
        self.assertLessEqual(measured_t2, t2 + 1.0 / sr)

        env.gate_off()
        release_samples = _run_until_stage(env, Env911Stage.IDLE, int(sr * 0.5))
        measured_t3 = release_samples / sr
        self.assertGreater(release_samples, 0)
        self.assertLessEqual(measured_t3, t3 + 1.0 / sr)

    def test_gate_off_from_multiple_levels(self) -> None:
        sr = 48000.0
        for label, steps_before_off, expected_stage in (
            ("early_attack", 50, Env911Stage.ATTACK),
            ("mid_attack", 250, Env911Stage.ATTACK),
            ("mid_decay", 1500, Env911Stage.DECAY),
            ("sustain", 6000, Env911Stage.SUSTAIN),
        ):
            with self.subTest(point=label):
                env = Env911(
                    sample_rate_hz=sr,
                    attack_time_s=0.02,
                    decay_time_s=0.05,
                    sustain_level=0.4,
                    release_time_s=0.08,
                )
                env.gate_on()
                for _ in range(steps_before_off):
                    env.process_sample()
                self.assertEqual(env.stage, expected_stage)
                start_level = env.output
                self.assertGreater(start_level, 0.0)
                env.gate_off()
                self.assertEqual(env.stage, Env911Stage.RELEASE)
                first_release = env.process_sample()
                self.assertLessEqual(first_release, start_level)
                n_idle = _run_until_stage(env, Env911Stage.IDLE, int(sr * 0.5))
                self.assertGreater(n_idle, 0)
                self.assertEqual(env.output, 0.0)

    def test_continuity_per_phase(self) -> None:
        sr = 48000.0
        env = Env911(
            sample_rate_hz=sr,
            attack_time_s=0.02,
            decay_time_s=0.05,
            sustain_level=0.5,
            release_time_s=0.08,
        )
        max_step = 0.05
        env.gate_on()
        prev = env.output
        for _ in range(int(sr * 0.1)):
            cur = env.process_sample()
            self.assertLessEqual(abs(cur - prev), max_step)
            prev = cur
        env.gate_off()
        for _ in range(int(sr * 0.2)):
            cur = env.process_sample()
            self.assertLessEqual(abs(cur - prev), max_step)
            prev = cur

    def test_retrigger_during_attack_decay_release_is_continuous(self) -> None:
        sr = 48000.0
        env = Env911(
            sample_rate_hz=sr,
            attack_time_s=0.02,
            decay_time_s=0.05,
            sustain_level=0.5,
            release_time_s=0.08,
        )

        # Retrigger tijdens ATTACK
        env.gate_on()
        for _ in range(100):
            env.process_sample()
        y_before = env.output
        env.gate_on()
        self.assertEqual(env.stage, Env911Stage.ATTACK)
        y_after = env.process_sample()
        self.assertGreaterEqual(y_after, y_before)

        # Retrigger tijdens DECAY
        _run_until_stage(env, Env911Stage.DECAY, int(sr * 0.1))
        for _ in range(100):
            env.process_sample()
        y_before = env.output
        env.gate_on()
        self.assertEqual(env.stage, Env911Stage.ATTACK)
        y_after = env.process_sample()
        self.assertGreaterEqual(y_after, y_before)

        # Retrigger tijdens RELEASE (geen sprong naar 0)
        env.gate_off()
        for _ in range(100):
            env.process_sample()
        y_before = env.output
        self.assertGreater(y_before, 0.0)
        env.gate_on()
        self.assertEqual(env.stage, Env911Stage.ATTACK)
        y_after = env.process_sample()
        self.assertGreaterEqual(y_after, y_before)


if __name__ == "__main__":
    unittest.main()
