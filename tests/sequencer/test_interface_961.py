import math
import unittest
from dsp.sequencer.interface_961 import Interface961, Interface961Error


class TestInterface961(unittest.TestCase):
    def test_voltage_logic_and_threshold_boundary(self):
        iface = Interface961(2.0, 0.0, 5.0)
        self.assertFalse(iface.v_to_s(1.99))
        self.assertTrue(iface.v_to_s(2.0))
        self.assertEqual(iface.s_to_v(False), 0.0)
        self.assertEqual(iface.s_to_v(True), 5.0)
        self.assertEqual(iface.s_to_v(42), 5.0)

    def test_invalid_configuration_and_input(self):
        with self.assertRaises(Interface961Error) as ctx:
            Interface961(v_low=5.0, v_high=5.0)
        self.assertEqual(ctx.exception.code, "invalid_parameter")
        iface = Interface961()
        with self.assertRaises(Interface961Error) as ctx:
            iface.v_to_s(math.nan)
        self.assertEqual(ctx.exception.code, "invalid_input")


if __name__ == "__main__":
    unittest.main()
