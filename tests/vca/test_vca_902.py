"""
Geïsoleerde unit-tests voor `dsp/vca/vca_902.py`.
"""

from __future__ import annotations

import math
import unittest

from dsp.vca.vca_902 import Vca902, Vca902Error, Vca902Mode


class TestVca902(unittest.TestCase):
    """Validatie van lineaire/exponentiële respons, differentiële uitgang, overflow en foutafhandeling."""

    def test_invalid_parameters_and_inputs(self) -> None:
        with self.assertRaises(Vca902Error) as ctx:
            Vca902(mode="invalid")  # type: ignore[arg-type]
        self.assertEqual(ctx.exception.code, "invalid_mode")

        with self.assertRaises(Vca902Error) as ctx:
            Vca902(cv_max=0.0)
        self.assertEqual(ctx.exception.code, "invalid_parameter")

        with self.assertRaises(Vca902Error) as ctx:
            Vca902(exp_dynamic_range_db=-20.0)
        self.assertEqual(ctx.exception.code, "invalid_parameter")

        vca = Vca902()
        with self.assertRaises(Vca902Error) as ctx:
            vca.process_sample(math.nan, 0.0, 0.5)
        self.assertEqual(ctx.exception.code, "invalid_input")

        with self.assertRaises(Vca902Error) as ctx:
            vca.process_sample(0.5, 0.0, math.inf)
        self.assertEqual(ctx.exception.code, "invalid_input")

    def test_linear_mode_and_differential_outputs(self) -> None:
        vca = Vca902(mode=Vca902Mode.LINEAR, cv_max=1.0)
        out = vca.process_sample(0.8, 0.3, 0.5)
        self.assertAlmostEqual(out.gain, 0.5, places=12)
        self.assertAlmostEqual(out.out_1, 0.25, places=12)
        self.assertAlmostEqual(out.out_2, -0.25, places=12)

    def test_exponential_mode(self) -> None:
        vca = Vca902(mode=Vca902Mode.EXPONENTIAL, cv_max=1.0, exp_dynamic_range_db=80.0)
        self.assertEqual(vca.compute_gain(0.0), 0.0)
        self.assertEqual(vca.compute_gain(1.0), 1.0)
        # Bij norm = 0.5 -> -40 dB -> amplitude = 0.01
        self.assertAlmostEqual(vca.compute_gain(0.5), 0.01, places=12)

    def test_clamping_and_initial_offset(self) -> None:
        vca = Vca902(mode=Vca902Mode.LINEAR, cv_max=1.0, initial_gain_offset=0.2)
        self.assertEqual(vca.compute_gain(-1.0), 0.0)
        self.assertAlmostEqual(vca.compute_gain(0.0), 0.2, places=12)
        self.assertEqual(vca.compute_gain(2.0), 1.0)

    def test_numeric_overflow_rejected(self) -> None:
        vca = Vca902(mode=Vca902Mode.LINEAR, cv_max=1.0, initial_gain_offset=1e308)
        with self.assertRaises(Vca902Error) as ctx:
            vca.process_sample(1e308, -1e308, 0.5)
        self.assertEqual(ctx.exception.code, "numeric_overflow")

        with self.assertRaises(Vca902Error) as ctx:
            vca.compute_gain(1e308)
        self.assertEqual(ctx.exception.code, "numeric_overflow")


if __name__ == "__main__":
    unittest.main()
