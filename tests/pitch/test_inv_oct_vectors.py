#!/usr/bin/env python3
"""Exercise every inv_oct JSON vector against the isolated C implementation.

This verifies only the mathematical/software contract. It does not validate any
historical Moog calibration or 921A/921B electrical conversion.
"""
from __future__ import annotations

import ctypes
import json
import math
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FIXTURE = ROOT / "dsp" / "pitch" / "inv_oct_vectors.json"
SENTINELS = {
    "NaN": math.nan,
    "Infinity": math.inf,
    "-Infinity": -math.inf,
}
ERRORS = {
    "invalid_numeric": 1,
    "domain_error": 2,
    "invalid_scale": 3,
    "invalid_reference": 4,
}


def number(value):
    return SENTINELS[value] if isinstance(value, str) and value in SENTINELS else float(value)


class Params(ctypes.Structure):
    _fields_ = [
        ("f_ref_hz", ctypes.c_double),
        ("v_ref_v", ctypes.c_double),
        ("volts_per_octave", ctypes.c_double),
    ]


class InvOctVectors(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if len(sys.argv) < 2:
            raise RuntimeError("Usage: test_inv_oct_vectors.py /path/to/libinv_oct.so")
        cls.lib = ctypes.CDLL(sys.argv[1])
        cls.lib.m55_inv_oct.argtypes = [
            ctypes.c_double,
            ctypes.POINTER(Params),
            ctypes.POINTER(ctypes.c_double),
        ]
        cls.lib.m55_inv_oct.restype = ctypes.c_int
        cls.fixture = json.loads(FIXTURE.read_text(encoding="utf-8"))
        cls.defaults = cls.fixture["default_parameters"]

    def parameters(self, vector):
        return Params(
            number(vector.get("f_ref_hz", self.defaults["f_ref_hz"])),
            number(vector.get("v_ref_v", self.defaults["v_ref_v"])),
            number(vector.get("volts_per_octave", self.defaults["volts_per_octave"])),
        )

    def test_all_valid_vectors(self):
        for vector in self.fixture["valid_vectors"]:
            with self.subTest(vector=vector["id"]):
                out = ctypes.c_double(-987.25)
                status = self.lib.m55_inv_oct(
                    number(vector["f_hz"]),
                    ctypes.byref(self.parameters(vector)),
                    ctypes.byref(out),
                )
                self.assertEqual(status, 0)
                expected = number(vector["expected_v"])
                tolerance = self.defaults["tolerance_v"]
                self.assertLessEqual(abs(out.value - expected), tolerance)
                if vector["id"] in {"ref_exact", "octave_up", "octave_down"}:
                    self.assertEqual(out.value, expected)

    def test_all_invalid_vectors_and_output_is_unchanged(self):
        for vector in self.fixture["invalid_vectors"]:
            with self.subTest(vector=vector["id"]):
                out = ctypes.c_double(123.456789)
                status = self.lib.m55_inv_oct(
                    number(vector["f_hz"]),
                    ctypes.byref(self.parameters(vector)),
                    ctypes.byref(out),
                )
                self.assertEqual(status, ERRORS[vector["expected_error"]])
                self.assertEqual(out.value, 123.456789)

    def test_null_pointer_contract(self):
        params = Params(440.0, 0.0, 1.0)
        out = ctypes.c_double(9.0)
        null_params = ctypes.POINTER(Params)()
        null_output = ctypes.POINTER(ctypes.c_double)()
        self.assertEqual(self.lib.m55_inv_oct(440.0, null_params, ctypes.byref(out)), 5)
        self.assertEqual(out.value, 9.0)
        self.assertEqual(self.lib.m55_inv_oct(440.0, ctypes.byref(params), null_output), 5)

    def test_extreme_finite_ratio_does_not_overflow_intermediate_division(self):
        params = Params(1.0e-308, 0.0, 1.0e-3)
        out = ctypes.c_double(0.0)
        status = self.lib.m55_inv_oct(1.0e308, ctypes.byref(params), ctypes.byref(out))
        self.assertEqual(status, 0)
        self.assertTrue(math.isfinite(out.value))
        self.assertAlmostEqual(out.value, (math.log2(1.0e308) - math.log2(1.0e-308)) * 1.0e-3, places=12)

    def test_unrepresentable_result_is_rejected_without_output_write(self):
        params = Params(1.0e-308, 0.0, 1.0e308)
        out = ctypes.c_double(77.0)
        status = self.lib.m55_inv_oct(1.0e308, ctypes.byref(params), ctypes.byref(out))
        self.assertEqual(status, 1)
        self.assertEqual(out.value, 77.0)


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]])
