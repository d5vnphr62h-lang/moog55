from __future__ import annotations
import unittest
from dsp.reverb.reverb_905 import Reverb905
class TestReverb905(unittest.TestCase):
    def test_impulse_echo(self)->None:
        r=Reverb905(delay_samples=4,feedback=0.5,mix=1.0)
        out=[r.process_sample(1.0 if n==0 else 0.0) for n in range(5)]
        self.assertEqual(out,[0.0,0.0,0.0,0.0,1.0])
if __name__=="__main__": unittest.main()
