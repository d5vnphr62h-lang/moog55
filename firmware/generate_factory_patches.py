#!/usr/bin/env python3
"""Generate the native C factory-patch table from the canonical JSON patches."""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATCH_DIR = ROOT / "patches"
OUT = ROOT / "firmware" / "app" / "factory_patches.c"
SRC = {
    "VCO1.OUT": "M55_SRC_VCO1_OUT", "VCO2.OUT": "M55_SRC_VCO2_OUT",
    "VCO3.OUT": "M55_SRC_VCO3_OUT", "LFO.OUT": "M55_SRC_LFO_OUT",
    "EG.OUT": "M55_SRC_EG1_OUT", "NOISE.OUT": "M55_SRC_NOISE",
    "VCF.OUT": "M55_SRC_VCF_OUT", "EG.TRIG": "M55_SRC_TRIG1",
    "S960.CV2": "M55_SRC_EXT1", "S960.CV3": "M55_SRC_EXT2",
}
DST = {
    "VCO1.CV": "M55_DST_VCO1_1V_OCT", "VCO1.FM": "M55_DST_VCO1_LIN_FM",
    "VCO2.CV": "M55_DST_VCO2_1V_OCT", "VCO2.FM": "M55_DST_VCO2_LIN_FM",
    "VCO3.CV": "M55_DST_VCO3_1V_OCT", "VCF.CV": "M55_DST_VCF_CUTOFF",
    "VCA.CV": "M55_DST_VCA_GAIN", "LFO.RATE": "M55_DST_LFO_RATE",
}
SIG = {"AUDIO": "M55_SIG_AUDIO", "CV": "M55_SIG_CV",
       "GATE": "M55_SIG_GATE", "TRIGGER": "M55_SIG_TRIGGER"}
WAVE = ["M55_WAVE_SINE", "M55_WAVE_TRIANGLE", "M55_WAVE_SAW", "M55_WAVE_RECT"]

def cf(value: float) -> str:
    s = format(float(value), ".8g")
    if "." not in s and "e" not in s.lower():
        s += ".0"
    return s + "f"

def c_array(values, render) -> str:
    return "{ " + ", ".join(render(v) for v in values) + " }"

# Canonical inputs are 35 persistent factory records; 13-init.json is separate and RAM-only.
def factory_paths():
    """all numbered factory patches except the separate 13-init.json."""
    return [p for p in sorted(PATCH_DIR.glob("[0-9][0-9]-*.json")) if p.name != "13-init.json"]

def main() -> None:
    paths = factory_paths()
    if len(paths) != 35:
        raise SystemExit(f"expected exactly 35 numbered factory patches, found {len(paths)}")
    patches = []
    for path in paths:
        patch = json.loads(path.read_text(encoding="utf-8"))
        p = patch["params"]
        name = patch["name"]
        if not name or len(name) > 15:
            raise SystemExit(f"{path.name}: patch name must fit the 15-character FM-1 display")
        cables = [c for c in patch.get("cables", []) if float(c["amount"]) != 0.0]
        if len(cables) > 12:
            raise SystemExit(f"{path.name}: exceeds the native 12-cable limit")
        cable_rows = []
        for cable in cables:
            try:
                cable_rows.append(
                    "{ %s, %s, %s, %s, true }" % (
                        SRC[cable["from"]], DST[cable["to"]],
                        SIG[cable["type"]], cf(cable["amount"])
                    )
                )
            except KeyError as exc:
                raise SystemExit(f"{path.name}: unsupported cable endpoint/type {exc}") from exc
        patches.append((name, p, cable_rows))

    rows = []
    for name, p, cables in patches:
        if len(p["wave"]) != 3 or len(p["baseHz"]) != 3:
            raise SystemExit(f"{name}: expected three oscillator parameter sets")
        rows.append("""    {
      .name = "%s", .poly_mode = %s, .octave_shift = %d, .master_gain = %s,
      .vco_wave = %s, .vco_base_hz = %s,
      .vco_fine_cents = %s, .vco_pw = %s,
      .vco_fm_index = %s, .mix = %s,
      .noise_mix = %s, .noise_mode = %s,
      .lfo_rate_hz = %s, .lfo_wave = %d, .lfo_pitch = %s, .lfo_amp = %s,
      .env_attack_s = %s, .env_decay_s = %s, .env_sustain = %s, .env_release_s = %s,
      .vcf_cutoff_hz = %s, .vcf_resonance = %s, .vca_exponential = %s, .vca_base_gain = %s,
      .glide_s = %s, .cable_count = %d, .cables = { %s }
    }""" % (
            name, "true" if p["poly"] else "false", int(p["octave"]), cf(p["master"]),
            c_array(p["wave"], lambda v: WAVE[int(v)]),
            c_array(p["baseHz"], cf), c_array(p["fine"], cf), c_array(p["pw"], cf),
            c_array(p["fmIndex"], cf), c_array(p["mix"], cf), cf(p["noiseMix"]),
            "M55_NOISE_PINK" if int(p["noise"]) else "M55_NOISE_WHITE",
            cf(p["lfoHz"]), int(p["lfoWave"]), cf(p["lfoPitch"]), cf(p["lfoAmp"]),
            cf(p["attack"]), cf(p["decay"]), cf(p["sustain"]), cf(p["release"]),
            cf(p["cutoff"]), cf(p["res"]), "true" if p["vcaExp"] else "false",
            cf(p["vcaGain"]), cf(p["glide"]), len(cables),
            ", ".join(cables) if cables else "{0}"
        ))

    source = """/* Generated from canonical numbered factory JSON. Do not edit by hand.
 * Run python3 firmware/generate_factory_patches.py to regenerate.
 * FX, sequencer and arpeggiator data are ported by their dedicated firmware modules. */
#include "factory_patches.h"
static const m55_patch_t FACTORY[M55_FACTORY_PATCH_COUNT] = {
%s
};
static const char *const FACTORY_NAMES[M55_FACTORY_PATCH_COUNT] = {
  %s
};
bool m55_factory_patch_get(unsigned index, m55_patch_t *out)
{
    if (!out || index >= M55_FACTORY_PATCH_COUNT) return false;
    *out = FACTORY[index];
    out->m55_952_mode = M55_952_OFF;
    out->m55_952_priority = M55_952_PRIO_LOW;
    out->m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
    return true;
}
const char *m55_factory_patch_name(unsigned index)
{
    return index < M55_FACTORY_PATCH_COUNT ? FACTORY_NAMES[index] : "INVALID";
}
""" % (",\n".join(rows), ", ".join('"%s"' % n for n, _, _ in patches))
    OUT.write_text(source, encoding="utf-8")
    print(f"generated {len(patches)} factory patches -> {OUT.relative_to(ROOT)}")
    generate_aux()


AUX_OUT = ROOT / "firmware" / "app" / "factory_aux.c"
RATE = {"1/8": "M55_RATE_1_8", "1/16": "M55_RATE_1_16", "1/32": "M55_RATE_1_32"}
ARP_MODE = {"UP": "M55_ARP_UP", "DOWN": "M55_ARP_DOWN", "INCL": "M55_ARP_INCL",
            "EXCL": "M55_ARP_EXCL", "RAND": "M55_ARP_RAND", "ORDER": "M55_ARP_ORDER",
            "REPEAT": "M55_ARP_REPEAT"}

def generate_aux() -> None:
    paths = factory_paths() + [PATCH_DIR / "13-init.json"]
    if len(paths) != 36:
        raise SystemExit(f"expected 35 factory patches plus 13-init.json, found {len(paths)} numbered JSON patches")
    rows = []
    for path in paths:
        patch = json.loads(path.read_text(encoding="utf-8"))
        q = patch["seq"]
        a = patch["arp"]
        z = patch["s960"]
        fx = patch["fx"]
        if len(q["patterns"]) != 16:
            raise SystemExit(f"{path.name}: expected 16 patterns")
        pattern_rows = []
        for pat in q["patterns"]:
            steps = pat["steps"]
            if not 1 <= int(pat["len"]) <= 16 or len(steps) != 16:
                raise SystemExit(f"{path.name}: each pattern needs length 1..16 and exactly 16 steps")
            step_rows = []
            for st in steps:
                note = int(st["n"])
                accent = float(st["a"])
                if not 0 <= note <= 127:
                    raise SystemExit(f"{path.name}: step note outside MIDI range")
                if not 0.0 <= accent <= 1.0:
                    raise SystemExit(f"{path.name}: step accent outside 0..1")
                step_rows.append("{ %d, %d, %d }" % (note, 1 if st["g"] else 0, round(accent * 127.0)))
            pattern_rows.append("{ .length = %d, .steps = { %s } }" %
                                (int(pat["len"]), ", ".join(step_rows)))
        kind = "M55_SEQ_960" if q.get("kind") == "960" else "M55_SEQ_PATTERN"
        if q["rate"] not in RATE or a["rate"] not in RATE or a["mode"] not in ARP_MODE:
            raise SystemExit(f"{path.name}: unsupported rate or arpeggiator mode")
        if not 30 <= int(q["bpm"]) <= 300 or not 30 <= int(a["bpm"]) <= 300:
            raise SystemExit(f"{path.name}: tempo outside 30..300 BPM")
        rows3 = ", ".join(c_array(row, cf) for row in z["rows"])
        ranges = c_array(z["ranges"], cf)
        stages = c_array(z["stage"], lambda v: str(int(v)))
        row = """    {
      .seq = { .bpm = %d, .rate = %s, .gate_percent = %d, .swing_percent = %d,
        .pattern = %d, .kind = %s, .patterns = { %s } },
      .arp = { .mode = %s, .octaves = %d, .rate = %s, .gate_percent = %d,
        .swing_percent = %d, .bpm = %d, .latch = %d },
      .s960 = { .rows = { %s }, .ranges = %s, .stage = %s, .chain = %d,
        .clock = %s, .gate = %s, .root = %d, .row3_time = %d },
      .fx = { .drive = %s, .delay_mix = %s, .delay_time = %s,
        .delay_feedback = %s, .reverb_mix = %s, .reverb_decay = %s }
    }""" % (
        int(q["bpm"]), RATE[q["rate"]], round(float(q["gate"]) * 100), int(q["swing"]),
        int(q["pat"]), kind, ", ".join(pattern_rows),
        ARP_MODE[a["mode"]], int(a["oct"]), RATE[a["rate"]], round(float(a["gate"]) * 100),
        int(a["swing"]), int(a["bpm"]), 1 if a["latch"] else 0,
        rows3, ranges, stages, int(z["chain"]), cf(z["clock"]), cf(z["gate"]),
        int(z["root"]), 1 if z["r3t"] else 0,
        cf(fx["drive"]), cf(fx["dly"]["mix"]), cf(fx["dly"]["time"]),
        cf(fx["dly"]["fb"]), cf(fx["rev"]["mix"]), cf(fx["rev"]["decay"])
    )
        rows.append(row)
    source = """/* Generated from numbered patch JSON files (13-init last). Do not edit by hand.
 * Contains sequencer, arpeggiator, 960 and FX metadata; unsupported DSP modules
 * remain stored but are not executed by the current firmware. */
#include "factory_aux.h"
static const m55_patch_aux_t FACTORY_AUX[M55_FACTORY_AUX_COUNT] = {
%s
};
bool m55_factory_aux_get(unsigned index, m55_patch_aux_t *out)
{
    if (!out || index >= M55_FACTORY_AUX_COUNT) return false;
    *out = FACTORY_AUX[index];
    return true;
}
""" % ",\n".join(rows)
    AUX_OUT.write_text(source, encoding="utf-8")
    print(f"generated {len(rows)} factory aux states -> {AUX_OUT.relative_to(ROOT)}")

if __name__ == "__main__":
    main()
