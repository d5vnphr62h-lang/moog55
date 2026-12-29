"""
Pariteitsscript: vergelijkt `dsp/envelopes/env_911_reference.py` met de
gecompileerde C-referentie `dsp/envelopes/env_911.c` via `ctypes`.

Controleert sample-voor-sample én fase-voor-fase:
  - volledige cyclus (IDLE -> ATTACK -> DECAY -> SUSTAIN -> RELEASE -> IDLE)
  - retrigger tijdens ATTACK, DECAY en RELEASE
  - gate-off vanaf vroege ATTACK, DECAY en SUSTAIN

Gebruik (vanaf de repo-root):
  cc -std=c11 -shared -fPIC -O2 -Idsp/envelopes dsp/envelopes/env_911.c -lm -o /tmp/libenv911.so
  python3 tests/envelopes/compare_env_911_parity.py /tmp/libenv911.so
"""

from __future__ import annotations

import ctypes
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from dsp.envelopes.env_911_reference import Env911, Env911Stage

STAGE_TO_INT = {
    Env911Stage.IDLE: 0,
    Env911Stage.ATTACK: 1,
    Env911Stage.DECAY: 2,
    Env911Stage.SUSTAIN: 3,
    Env911Stage.RELEASE: 4,
}


class CEnv911(ctypes.Structure):
    _fields_ = [
        ("sample_rate_hz", ctypes.c_double),
        ("attack_time_s", ctypes.c_double),
        ("decay_time_s", ctypes.c_double),
        ("sustain_level", ctypes.c_double),
        ("release_time_s", ctypes.c_double),
        ("stage", ctypes.c_int),
        ("output", ctypes.c_double),
        ("gate_high", ctypes.c_int),
    ]


def _run_scenario(
    lib: ctypes.CDLL,
    name: str,
    events: dict[int, str],
    num_samples: int,
) -> float:
    sr, t1, t2, sus, t3 = 48000.0, 0.02, 0.05, 0.5, 0.08
    py_env = Env911(sr, t1, t2, sus, t3)
    c_env = CEnv911()
    st = lib.m55_env_911_init(ctypes.byref(c_env), sr, t1, t2, sus, t3)
    assert st == 0, f"C init failed in {name}: {st}"

    max_err = 0.0
    out_y = ctypes.c_double(0.0)
    for n in range(num_samples):
        ev = events.get(n)
        if ev == "on":
            py_env.gate_on()
            assert lib.m55_env_911_gate_on(ctypes.byref(c_env)) == 0
        elif ev == "off":
            py_env.gate_off()
            assert lib.m55_env_911_gate_off(ctypes.byref(c_env)) == 0

        y_py = py_env.process_sample()
        st = lib.m55_env_911_process_sample(ctypes.byref(c_env), ctypes.byref(out_y))
        assert st == 0, f"C process failed in {name}: {st}"

        assert c_env.stage == STAGE_TO_INT[py_env.stage], (
            f"Stage mismatch in {name} at sample {n}: "
            f"py={py_env.stage.name}, c={c_env.stage}"
        )
        err = abs(y_py - out_y.value)
        if err > max_err:
            max_err = err

    print(f"[{name}] max |y_py - y_c| = {max_err:.3e}")
    return max_err


def main() -> int:
    lib_path = sys.argv[1] if len(sys.argv) > 1 else "/tmp/libenv911.so"
    lib = ctypes.CDLL(lib_path)

    lib.m55_env_911_init.argtypes = [
        ctypes.POINTER(CEnv911),
        ctypes.c_double,
        ctypes.c_double,
        ctypes.c_double,
        ctypes.c_double,
        ctypes.c_double,
    ]
    lib.m55_env_911_init.restype = ctypes.c_int

    for fn in ("m55_env_911_gate_on", "m55_env_911_gate_off"):
        getattr(lib, fn).argtypes = [ctypes.POINTER(CEnv911)]
        getattr(lib, fn).restype = ctypes.c_int

    lib.m55_env_911_process_sample.argtypes = [
        ctypes.POINTER(CEnv911),
        ctypes.POINTER(ctypes.c_double),
    ]
    lib.m55_env_911_process_sample.restype = ctypes.c_int

    scenarios = [
        ("full_cycle", {0: "on", 6000: "off"}, 14000),
        (
            "retrigger_all_phases",
            {0: "on", 250: "on", 1500: "on", 3500: "off", 3800: "on", 8000: "off"},
            14000,
        ),
        ("gate_off_early_attack", {0: "on", 50: "off"}, 5000),
        # At sample 1500 the envelope is still in DECAY for these parameters.
        ("gate_off_mid_decay", {0: "on", 1500: "off"}, 6000),
        ("gate_off_sustain", {0: "on", 6000: "off"}, 10000),
    ]

    tol = 1e-12
    max_global = max(_run_scenario(lib, name, ev, n) for name, ev, n in scenarios)

    if max_global <= tol:
        print(f"PASS: Python en C komen overeen binnen tolerantie {tol:.1e}.")
        return 0

    print(f"FAIL: maximale afwijking {max_global:.3e} > {tol:.1e}.")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
