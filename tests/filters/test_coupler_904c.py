from __future__ import annotations
import math
import unittest
from dsp.filters.coupler_904c import Coupler904C,Coupler904CError,Coupler904CMode
class TestCoupler904C(unittest.TestCase):
    def test_modes_and_errors(self)->None:
        cp_bp=Coupler904C(Coupler904CMode.BANDPASS)
        self.assertAlmostEqual(cp_bp.combine_parallel(0.8,0.2),0.2)
        cp_br=Coupler904C(Coupler904CMode.BANDREJECT)
        self.assertAlmostEqual(cp_br.combine_parallel(0.8,0.2),0.5)
        with self.assertRaises(Coupler904CError) as ctx: cp_br.combine_parallel(math.nan,0.2)
        self.assertEqual(ctx.exception.code,"invalid_input")
if __name__=="__main__": unittest.main()
