import math
import unittest
from dsp.filters.highpass_904b import Highpass904B, Highpass904BError


def measure_gain_db(flt, freq_hz, amp=0.01):
    flt.reset()
    insq = outsq = 0.0
    count = 0
    for n in range(6000):
        x = amp * math.sin(2.0 * math.pi * freq_hz * n / flt.sample_rate_hz)
        y = flt.process_sample(x)
        if n >= 3000:
            insq += x * x
            outsq += y * y
            count += 1
    return 20.0 * math.log10(max(math.sqrt(outsq / count), 1e-18) /
                             max(math.sqrt(insq / count), 1e-18))


class TestHighpass904B(unittest.TestCase):
    def test_invalid_parameters_and_signal(self):
        with self.assertRaises(Highpass904BError):
            Highpass904B(sample_rate_hz=0.0)
        with self.assertRaises(Highpass904BError):
            Highpass904B(sample_rate_hz=48000.0, cutoff_hz=24000.0)
        flt = Highpass904B()
        with self.assertRaises(Highpass904BError):
            flt.process_sample(math.nan)

    def test_dc_blocking_and_passband(self):
        flt = Highpass904B()
        for _ in range(4000):
            y = flt.process_sample(0.1)
        self.assertLess(abs(y), 1e-4)
        self.assertGreater(measure_gain_db(flt, 10000.0), -2.0)
        self.assertLess(measure_gain_db(flt, 100.0), -40.0)

    def test_internal_overflow_preserves_state(self):
        flt = Highpass904B()
        flt.state = [-1e308, 0.0, 0.0, 0.0]
        before = list(flt.state)
        with self.assertRaises(Highpass904BError) as ctx:
            flt.process_sample(1e308)
        self.assertEqual(ctx.exception.code, "numeric_overflow")
        self.assertEqual(flt.state, before)

    def test_invalid_dt_coefficient_preserves_state(self):
        flt = Highpass904B()
        flt.sample_rate_hz = 1e308
        flt.oversample = 2
        before = list(flt.state)
        with self.assertRaises(Highpass904BError) as ctx:
            flt.process_sample(0.1)
        self.assertEqual(ctx.exception.code, "numeric_overflow")
        self.assertEqual(flt.state, before)


if __name__ == "__main__":
    unittest.main()
