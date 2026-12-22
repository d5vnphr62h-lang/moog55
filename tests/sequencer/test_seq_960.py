"""
Geïsoleerde unit-tests voor `dsp/sequencer/seq_960_reference.py`.

Test:
  1. Parametervalidatie (sample_rate, clock_rate, stage-index, CV-waarden, StageMode)
  2. Basisloop door alle 8 stappen (0..7 -> 0) met juiste CV-rijen (A, B, C)
  3. SKIP-gedrag inclusief beveiliging wanneer alle 8 stappen op SKIP staan
  4. STOP-gedrag (activeert stop-stap, zet running=False, geeft trigger_pulse=True)
  5. Interne kloktiming en externe shift-triggers
  6. Directe stage-selectie en reset
  7. Gelijktijdige externe en interne shift
  8. Klokfrequentie boven sample rate
  9. Toestandbehoud na ongeldige invoer
"""

from __future__ import annotations

import math
import unittest

from dsp.sequencer.seq_960_reference import NUM_STAGES, Seq960, Seq960Error, StageMode


class TestSeq960(unittest.TestCase):
    """Validatie van de discrete 960-toestandsmachine."""

    def test_invalid_parameters(self) -> None:
        with self.assertRaises(Seq960Error) as ctx:
            Seq960(sample_rate_hz=0.0)
        self.assertEqual(ctx.exception.code, "invalid_sample_rate")

        with self.assertRaises(Seq960Error) as ctx:
            Seq960(sample_rate_hz=math.nan)
        self.assertEqual(ctx.exception.code, "invalid_sample_rate")

        with self.assertRaises(Seq960Error) as ctx:
            Seq960(clock_rate_hz=-1.0)
        self.assertEqual(ctx.exception.code, "invalid_clock_rate")

        with self.assertRaises(Seq960Error) as ctx:
            Seq960(clock_rate_hz=math.inf)
        self.assertEqual(ctx.exception.code, "invalid_clock_rate")

        seq = Seq960()
        with self.assertRaises(Seq960Error) as ctx:
            seq.set_stage_values(8, row_a=0.0)
        self.assertEqual(ctx.exception.code, "invalid_stage")

        with self.assertRaises(Seq960Error) as ctx:
            seq.set_stage_values(-1, row_a=0.0)
        self.assertEqual(ctx.exception.code, "invalid_stage")

        with self.assertRaises(Seq960Error) as ctx:
            seq.set_stage_values(0, row_a=math.nan)
        self.assertEqual(ctx.exception.code, "invalid_cv_value")

        with self.assertRaises(Seq960Error) as ctx:
            seq.set_stage_values(0, mode="invalid")  # type: ignore[arg-type]
        self.assertEqual(ctx.exception.code, "invalid_mode")

    def test_basic_cycle_and_cv_rows(self) -> None:
        seq = Seq960(sample_rate_hz=48000.0, clock_rate_hz=0.0)
        for s in range(NUM_STAGES):
            seq.set_stage_values(
                s,
                row_a=float(s) * 0.5,
                row_b=-float(s) * 0.25,
                row_c=1.0 + float(s),
                mode=StageMode.NORMAL,
            )

        out0 = seq.process_sample()
        self.assertEqual(out0.stage, 0)
        self.assertEqual(out0.row_a, 0.0)
        self.assertFalse(out0.trigger_pulse)

        for expected_stage in (1, 2, 3, 4, 5, 6, 7, 0):
            out = seq.process_sample(external_shift=True)
            self.assertEqual(out.stage, expected_stage)
            self.assertAlmostEqual(out.row_a, expected_stage * 0.5)
            self.assertAlmostEqual(out.row_b, -expected_stage * 0.25)
            self.assertAlmostEqual(out.row_c, 1.0 + expected_stage)
            self.assertTrue(out.trigger_pulse)

    def test_skip_and_all_skip_guard(self) -> None:
        seq = Seq960()
        seq.set_stage_values(1, mode=StageMode.SKIP)
        seq.set_stage_values(2, mode=StageMode.SKIP)
        self.assertTrue(seq.shift())
        self.assertEqual(seq.stage, 3)

        seq.start()
        for s in range(NUM_STAGES):
            seq.set_stage_values(s, mode=StageMode.SKIP)
        triggered = seq.shift()
        self.assertFalse(triggered)
        self.assertFalse(seq.running)
        self.assertEqual(seq.stage, 3)

    def test_stop_stage_halts_sequence_with_trigger(self) -> None:
        seq = Seq960()
        seq.set_stage_values(2, mode=StageMode.STOP)
        seq.start()

        self.assertTrue(seq.shift())
        self.assertEqual(seq.stage, 1)
        self.assertTrue(seq.running)

        self.assertTrue(seq.shift())
        self.assertEqual(seq.stage, 2)
        self.assertFalse(seq.running)

    def test_internal_clock_advances_stage(self) -> None:
        seq = Seq960(sample_rate_hz=100.0, clock_rate_hz=10.0)
        seq.start()
        triggers = []
        for n in range(25):
            out = seq.process_sample()
            if out.trigger_pulse:
                triggers.append((n, out.stage))
        self.assertEqual(triggers, [(9, 1), (19, 2)])

    def test_select_stage_and_reset(self) -> None:
        seq = Seq960(sample_rate_hz=48000.0, clock_rate_hz=2.0)
        seq.start()
        seq.select_stage(5)
        self.assertEqual(seq.stage, 5)
        self.assertTrue(seq.running)

        seq.reset()
        self.assertEqual(seq.stage, 0)
        self.assertFalse(seq.running)

    def test_simultaneous_external_and_internal_shift(self) -> None:
        # 25/100 = 0.25 is exactly representable in binary; this avoids
        # making the boundary assertion depend on accumulated 0.1 rounding.
        seq = Seq960(sample_rate_hz=100.0, clock_rate_hz=25.0)
        seq.start()
        for _ in range(3):
            seq.process_sample()
        out = seq.process_sample(external_shift=True)
        self.assertEqual(out.stage, 2)
        self.assertTrue(out.trigger_pulse)

    def test_clock_rate_above_sample_rate(self) -> None:
        seq = Seq960(sample_rate_hz=100.0, clock_rate_hz=250.0)
        seq.start()
        out = seq.process_sample()
        self.assertEqual(out.stage, 1)
        self.assertTrue(out.trigger_pulse)
        self.assertLess(seq._phase, 1.0)

    def test_state_preserved_after_invalid_input(self) -> None:
        seq = Seq960(sample_rate_hz=48000.0, clock_rate_hz=4.0)
        seq.set_stage_values(0, row_a=1.5, row_b=-0.5, row_c=2.0, mode=StageMode.NORMAL)
        seq.start()
        seq.select_stage(3)

        with self.assertRaises(Seq960Error):
            seq.set_clock_rate(-5.0)
        self.assertEqual(seq.clock_rate_hz, 4.0)

        with self.assertRaises(Seq960Error):
            seq.select_stage(99)
        self.assertEqual(seq.stage, 3)

        with self.assertRaises(Seq960Error):
            seq.set_stage_values(0, row_a=math.nan)
        self.assertEqual(seq.row_a[0], 1.5)
        self.assertTrue(seq.running)

        # A later invalid field must not leave an earlier valid field committed.
        with self.assertRaises(Seq960Error) as ctx:
            seq.set_stage_values(0, row_a=9.0, row_b=math.inf, row_c=8.0)
        self.assertEqual(ctx.exception.code, "invalid_cv_value")
        self.assertEqual(seq.row_a[0], 1.5)
        self.assertEqual(seq.row_b[0], -0.5)
        self.assertEqual(seq.row_c[0], 2.0)
        self.assertEqual(seq.modes[0], StageMode.NORMAL)


if __name__ == "__main__":
    unittest.main()
