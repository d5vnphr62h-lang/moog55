from __future__ import annotations
import unittest
from dsp.filters.filters_923 import Filters923,Filters923Error
class TestFilters923(unittest.TestCase):
    def test_lp_passes_dc_and_hp_blocks_dc(self)->None:
        f=Filters923(48000.0,1000.0,200.0)
        for _ in range(4000):
            y_lp=f.process_lp(1.0); y_hp=f.process_hp(1.0)
        self.assertGreater(y_lp,0.99); self.assertLess(abs(y_hp),0.01)
if __name__=="__main__": unittest.main()
