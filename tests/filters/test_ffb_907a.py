from __future__ import annotations
import unittest
from dsp.filters.ffb_907a import Ffb907AError,FixedFilterBank907A
class TestFixedFilterBank907A(unittest.TestCase):
    def test_band_gain_validation(self)->None:
        ffb=FixedFilterBank907A(48000.0); ffb.set_band_gain(0,0.5); self.assertEqual(ffb.gains[0],0.5)
        with self.assertRaises(Ffb907AError) as ctx: ffb.set_band_gain(10,0.5)
        self.assertEqual(ctx.exception.code,"invalid_band")
if __name__=="__main__": unittest.main()
