import unittest
from dsp.envelopes.trig_delay_911a import DualTriggerDelay911A, TrigDelay911AError, MAX_COUNTER_SAMPLES


class TestDualTriggerDelay911A(unittest.TestCase):
    def test_both_channels_are_independent(self):
        td = DualTriggerDelay911A(100.0)
        td.set_channel_times(0, delay_s=0.02, width_s=0.02)
        td.set_channel_times(1, delay_s=0.0, width_s=0.01)
        self.assertFalse(td.process_sample(0, True))
        self.assertTrue(td.process_sample(1, True))
        self.assertFalse(td.process_sample(0, True))
        self.assertTrue(td.process_sample(0, True))

    def test_held_high_does_not_retrigger_and_low_then_high_does(self):
        td = DualTriggerDelay911A(100.0)
        td.set_channel_times(0, delay_s=0.02, width_s=0.02)
        self.assertFalse(td.process_sample(0, True))
        self.assertFalse(td.process_sample(0, True))
        self.assertTrue(td.process_sample(0, True))
        self.assertTrue(td.process_sample(0, True))
        self.assertFalse(td.process_sample(0, True))
        self.assertFalse(td.process_sample(0, False))
        self.assertFalse(td.process_sample(0, True))
        self.assertFalse(td.process_sample(0, True))
        self.assertTrue(td.process_sample(0, True))

    def test_zero_delay_and_exact_active_width(self):
        td = DualTriggerDelay911A(100.0)
        td.set_channel_times(0, delay_s=0.0, width_s=0.02)
        self.assertTrue(td.process_sample(0, True))
        self.assertTrue(td.process_sample(0, True))
        self.assertFalse(td.process_sample(0, True))

    def test_invalid_rate_guarded_in_setter(self):
        td = DualTriggerDelay911A(100.0)
        td.sample_rate_hz = 0.0
        with self.assertRaises(TrigDelay911AError) as ctx:
            td.set_channel_times(0, delay_s=0.1, width_s=0.1)
        self.assertEqual(ctx.exception.code, "invalid_sample_rate")

    def test_counter_boundary_and_overflow(self):
        td = DualTriggerDelay911A(1.0)
        td.set_channel_times(0, delay_s=float(MAX_COUNTER_SAMPLES), width_s=1.0)
        old = (td.channels[0].delay_s, td.channels[0].width_s)
        with self.assertRaises(TrigDelay911AError) as ctx:
            td.set_channel_times(0, delay_s=float(MAX_COUNTER_SAMPLES) + 1.0, width_s=1.0)
        self.assertEqual(ctx.exception.code, "numeric_overflow")
        self.assertEqual((td.channels[0].delay_s, td.channels[0].width_s), old)


if __name__ == "__main__":
    unittest.main()
