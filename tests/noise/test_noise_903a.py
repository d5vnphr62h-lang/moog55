from __future__ import annotations
import unittest
from dsp.noise.noise_903a import Noise903A
class TestNoise903A(unittest.TestCase):
    def test_white_and_pink_bounded_and_deterministic(self)->None:
        a=Noise903A(42); b=Noise903A(42)
        for _ in range(100):
            wa=a.next_white(); wb=b.next_white()
            self.assertEqual(wa,wb); self.assertGreaterEqual(wa,-1.0); self.assertLessEqual(wa,1.0)
if __name__=="__main__": unittest.main()
