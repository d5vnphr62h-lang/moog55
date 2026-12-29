import math
import unittest
from dsp.sequencer.switch_962 import SequentialSwitch962, Switch962Error


class TestSequentialSwitch962(unittest.TestCase):
    def test_cycle_and_select(self):
        sw = SequentialSwitch962()
        self.assertEqual(sw.process_sample(1.0, 2.0, 3.0), 1.0)
        self.assertEqual(sw.process_sample(1.0, 2.0, 3.0, True), 2.0)
        self.assertEqual(sw.process_sample(1.0, 2.0, 3.0, True), 3.0)
        self.assertEqual(sw.process_sample(1.0, 2.0, 3.0, True), 1.0)
        sw.select(2)
        self.assertEqual(sw.process_sample(1.0, 2.0, 3.0), 3.0)

    def test_invalid_inputs_preserve_state(self):
        sw = SequentialSwitch962()
        sw.select(1)
        with self.assertRaises(Switch962Error) as ctx:
            sw.select(3)
        self.assertEqual(ctx.exception.code, "invalid_channel")
        self.assertEqual(sw.index, 1)
        with self.assertRaises(Switch962Error) as ctx:
            sw.process_sample(1.0, math.nan, 3.0, shift_trigger=True)
        self.assertEqual(ctx.exception.code, "invalid_input")
        self.assertEqual(sw.index, 1)

    def test_corrupted_internal_index_is_rejected(self):
        sw = SequentialSwitch962()
        sw.index = 9
        with self.assertRaises(Switch962Error) as ctx:
            sw.process_sample(1.0, 2.0, 3.0, shift_trigger=True)
        self.assertEqual(ctx.exception.code, "invalid_channel")
        self.assertEqual(sw.index, 9)


if __name__ == "__main__":
    unittest.main()
