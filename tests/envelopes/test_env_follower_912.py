from __future__ import annotations
import math
import unittest
from dsp.envelopes.env_follower_912 import EnvFollower912, EnvFollower912Error

class TestEnvFollower912(unittest.TestCase):
    def test_attack_release_and_trigger(self) -> None:
        ef=EnvFollower912(sample_rate_hz=1000.0,attack_s=0.0,release_s=0.01,threshold=0.5)
        out=ef.process_sample(-0.8)
        self.assertAlmostEqual(out.envelope,0.8)
        self.assertTrue(out.trigger)
        out2=ef.process_sample(0.0)
        self.assertLess(out2.envelope,0.8)
        self.assertGreater(out2.envelope,0.0)
    def test_invalid_inputs(self) -> None:
        ef=EnvFollower912()
        with self.assertRaises(EnvFollower912Error) as ctx: ef.process_sample(math.nan)
        self.assertEqual(ctx.exception.code,"invalid_input")
if __name__=="__main__": unittest.main()
