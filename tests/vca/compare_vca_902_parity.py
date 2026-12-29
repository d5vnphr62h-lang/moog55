"""
Pariteitsscript: vergelijkt dsp/vca/vca_902.py met de gecompileerde
C-referentie dsp/vca/vca_902.c via ctypes.

Gebruik:
  cc -std=c11 -shared -fPIC -O2 -Idsp/vca dsp/vca/vca_902.c -lm -o /tmp/libvca902.so
  python3 tests/vca/compare_vca_902_parity.py /tmp/libvca902.so
"""
from __future__ import annotations

import ctypes
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from dsp.vca.vca_902 import Vca902, Vca902Mode


class CVca902Output(ctypes.Structure):
    _fields_ = [("out_1", ctypes.c_double), ("out_2", ctypes.c_double), ("gain", ctypes.c_double)]


class CVca902(ctypes.Structure):
    _fields_ = [
        ("mode", ctypes.c_int),
        ("cv_max", ctypes.c_double),
        ("exp_dynamic_range_db", ctypes.c_double),
        ("initial_gain_offset", ctypes.c_double),
    ]


def main() -> int:
    lib_path = sys.argv[1] if len(sys.argv) > 1 else "/tmp/libvca902.so"
    lib = ctypes.CDLL(lib_path)
    lib.m55_vca_902_init.argtypes = [
        ctypes.POINTER(CVca902), ctypes.c_int, ctypes.c_double, ctypes.c_double, ctypes.c_double
    ]
    lib.m55_vca_902_init.restype = ctypes.c_int
    lib.m55_vca_902_process_sample.argtypes = [
        ctypes.POINTER(CVca902), ctypes.c_double, ctypes.c_double, ctypes.c_double,
        ctypes.POINTER(CVca902Output)
    ]
    lib.m55_vca_902_process_sample.restype = ctypes.c_int

    tol = 1e-12
    c_out = CVca902Output()
    for mode, mode_int in ((Vca902Mode.LINEAR, 0), (Vca902Mode.EXPONENTIAL, 1)):
        py_vca = Vca902(
            mode=mode, cv_max=1.0, exp_dynamic_range_db=80.0, initial_gain_offset=0.1
        )
        c_vca = CVca902()
        assert lib.m55_vca_902_init(ctypes.byref(c_vca), mode_int, 1.0, 80.0, 0.1) == 0
        for i in range(-2, 13):
            cv = i * 0.1
            py_out = py_vca.process_sample(0.75, -0.25, cv)
            status = lib.m55_vca_902_process_sample(
                ctypes.byref(c_vca), 0.75, -0.25, cv, ctypes.byref(c_out)
            )
            assert status == 0
            assert abs(py_out.gain - c_out.gain) <= tol
            assert abs(py_out.out_1 - c_out.out_1) <= tol
            assert abs(py_out.out_2 - c_out.out_2) <= tol

    print(f"PASS: Python en C (902 VCA) komen overeen binnen tolerantie {tol:.1e}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
