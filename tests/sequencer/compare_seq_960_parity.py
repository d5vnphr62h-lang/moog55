"""
Pariteitsscript: vergelijkt `dsp/sequencer/seq_960.py` met de gecompileerde
C-referentie `dsp/sequencer/seq_960.c` via `ctypes`.

Controleert sample-voor-sample:
  - actieve stap (`stage`)
  - CV-rijen (`row_a`, `row_b`, `row_c`)
  - `trigger_pulse` en `running`
  - SKIP, alle-stappen-SKIP en STOP-overgangen

Gebruik (vanaf de repo-root):
  cc -std=c11 -shared -fPIC -O2 -Idsp/sequencer dsp/sequencer/seq_960.c -lm -o /tmp/libseq960.so
  python3 tests/sequencer/compare_seq_960_parity.py /tmp/libseq960.so
"""

from __future__ import annotations

import ctypes
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from dsp.sequencer.seq_960 import NUM_STAGES, Seq960, StageMode


MODE_TO_INT = {
    StageMode.NORMAL: 0,
    StageMode.SKIP: 1,
    StageMode.STOP: 2,
}


class CSeq960Output(ctypes.Structure):
    _fields_ = [
        ("stage", ctypes.c_int),
        ("row_a", ctypes.c_double),
        ("row_b", ctypes.c_double),
        ("row_c", ctypes.c_double),
        ("trigger_pulse", ctypes.c_int),
        ("running", ctypes.c_int),
    ]


class CSeq960(ctypes.Structure):
    _fields_ = [
        ("sample_rate_hz", ctypes.c_double),
        ("clock_rate_hz", ctypes.c_double),
        ("row_a", ctypes.c_double * NUM_STAGES),
        ("row_b", ctypes.c_double * NUM_STAGES),
        ("row_c", ctypes.c_double * NUM_STAGES),
        ("modes", ctypes.c_int * NUM_STAGES),
        ("stage", ctypes.c_int),
        ("running", ctypes.c_int),
        ("phase", ctypes.c_double),
    ]


def main() -> int:
    lib_path = sys.argv[1] if len(sys.argv) > 1 else "/tmp/libseq960.so"
    lib = ctypes.CDLL(lib_path)

    lib.m55_seq_960_init.argtypes = [ctypes.POINTER(CSeq960), ctypes.c_double, ctypes.c_double]
    lib.m55_seq_960_init.restype = ctypes.c_int

    lib.m55_seq_960_set_stage_values.argtypes = [
        ctypes.POINTER(CSeq960),
        ctypes.c_int,
        ctypes.c_double,
        ctypes.c_double,
        ctypes.c_double,
        ctypes.c_int,
    ]
    lib.m55_seq_960_set_stage_values.restype = ctypes.c_int

    lib.m55_seq_960_start.argtypes = [ctypes.POINTER(CSeq960)]
    lib.m55_seq_960_start.restype = ctypes.c_int

    lib.m55_seq_960_process_sample.argtypes = [
        ctypes.POINTER(CSeq960),
        ctypes.c_int,
        ctypes.POINTER(CSeq960Output),
    ]
    lib.m55_seq_960_process_sample.restype = ctypes.c_int

    sr = 100.0
    clk = 10.0
    py_seq = Seq960(sample_rate_hz=sr, clock_rate_hz=clk)
    c_seq = CSeq960()
    assert lib.m55_seq_960_init(ctypes.byref(c_seq), sr, clk) == 0

    modes = [
        StageMode.NORMAL,
        StageMode.SKIP,
        StageMode.NORMAL,
        StageMode.NORMAL,
        StageMode.STOP,
        StageMode.NORMAL,
        StageMode.SKIP,
        StageMode.NORMAL,
    ]
    for s in range(NUM_STAGES):
        ra = float(s) * 0.5
        rb = -float(s) * 0.25
        rc = 1.0 + float(s)
        py_seq.set_stage_values(s, row_a=ra, row_b=rb, row_c=rc, mode=modes[s])
        assert (
            lib.m55_seq_960_set_stage_values(
                ctypes.byref(c_seq), s, ra, rb, rc, MODE_TO_INT[modes[s]]
            )
            == 0
        )

    py_seq.start()
    assert lib.m55_seq_960_start(ctypes.byref(c_seq)) == 0

    c_out = CSeq960Output()
    external_shifts = {5, 17}
    for n in range(60):
        ext = n in external_shifts
        py_out = py_seq.process_sample(external_shift=ext)
        assert (
            lib.m55_seq_960_process_sample(ctypes.byref(c_seq), int(ext), ctypes.byref(c_out))
            == 0
        )

        assert py_out.stage == c_out.stage, f"stage mismatch at {n}: py={py_out.stage}, c={c_out.stage}"
        assert py_out.row_a == c_out.row_a, f"row_a mismatch at {n}"
        assert py_out.row_b == c_out.row_b, f"row_b mismatch at {n}"
        assert py_out.row_c == c_out.row_c, f"row_c mismatch at {n}"
        assert int(py_out.trigger_pulse) == c_out.trigger_pulse, f"trigger mismatch at {n}"
        assert int(py_out.running) == c_out.running, f"running mismatch at {n}"

    print("PASS: Python en C (960 Sequential Controller) zijn sample-voor-sample identiek.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
