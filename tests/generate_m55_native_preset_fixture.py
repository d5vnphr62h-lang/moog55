#!/usr/bin/env python3
"""Generate a C fixture from the canonical 17-preset JSON fixture.

The generator runs in CI before the native C importer regression test.

This is a test adapter only. It maps the JSON DSP subset into the typed native
import boundary; it does not persist presets or convert FX/SEQ/ARP/S960 data.
"""
import json
import pathlib
import sys

source = pathlib.Path(sys.argv[1])
output = pathlib.Path(sys.argv[2])
patches = json.loads(source.read_text(encoding="utf-8"))
if len(patches) != 17:
    raise SystemExit(f"expected 17 patches, got {len(patches)}")

SRC = {
    "VCO1.OUT":"M55_SRC_VCO1_OUT", "VCO2.OUT":"M55_SRC_VCO2_OUT",
    "VCO3.OUT":"M55_SRC_VCO3_OUT", "LFO.OUT":"M55_SRC_LFO_OUT",
    "EG.OUT":"M55_SRC_EG1_OUT", "EGA.OUT":"M55_SRC_EG1_OUT",
    "EGB.OUT":"M55_SRC_EG2_OUT", "NOISE.OUT":"M55_SRC_NOISE",
    "VCF.OUT":"M55_SRC_VCF_OUT", "EG.TRIG":"M55_SRC_TRIG1",
    "EGA.TRIG":"M55_SRC_TRIG1", "EGB.TRIG":"M55_SRC_TRIG1",
    "S960.CV2":"M55_SRC_EXT1", "S960.CV3":"M55_SRC_EXT2",
}
DST = {
    "VCO1.CV":"M55_DST_VCO1_1V_OCT", "VCO1.FM":"M55_DST_VCO1_LIN_FM",
    "VCO2.CV":"M55_DST_VCO2_1V_OCT", "VCO2.FM":"M55_DST_VCO2_LIN_FM",
    "VCO3.CV":"M55_DST_VCO3_1V_OCT", "VCO3.FM":"M55_DST_VCO3_LIN_FM",
    "VCO1.PW":"M55_DST_VCO1_PWM", "VCO2.PW":"M55_DST_VCO2_PWM",
    "VCO3.PW":"M55_DST_VCO3_PWM", "VCO2.SYNC":"M55_DST_VCO2_SYNC",
    "VCO3.SYNC":"M55_DST_VCO3_SYNC", "VCF.CV":"M55_DST_VCF_CUTOFF",
    "VCA.CV":"M55_DST_VCA_GAIN", "LFO.RATE":"M55_DST_LFO_RATE",
}
SIG = {"AUDIO":"M55_SIG_AUDIO", "CV":"M55_SIG_CV",
       "GATE":"M55_SIG_GATE", "TRIGGER":"M55_SIG_TRIGGER"}
WAVE = ["M55_WAVE_SINE", "M55_WAVE_TRIANGLE", "M55_WAVE_SAW", "M55_WAVE_RECT"]
NOISE = ["M55_NOISE_WHITE", "M55_NOISE_PINK"]

def f(x):
    value = f"{float(x):.9g}"
    if "." not in value and "e" not in value.lower():
        value += ".0"
    return value + "f"
def eg(params, legacy):
    e = params.get(legacy)
    if e is None:
        return "{0.0f, " + f(params["attack"]) + ", " + f(params["decay"]) + ", " + f(params["sustain"]) + ", " + f(params["release"]) + "}"
    return "{" + ", ".join(f(e[k]) for k in ("delay","attack","decay","sustain","release")) + "}"

lines = [
    "/* Generated from tests/fixtures/m55-17-presets.json; do not edit. */",
    "static const m55_preset_dsp_input_t native_presets[17] = {"
]
for p in patches:
    q = p["params"]
    if len(p.get("cables", [])) > 12:
        raise SystemExit(p["id"] + ": cable count exceeds native capacity")
    cables = []
    for c in p.get("cables", []):
        if c["from"] not in SRC or c["to"] not in DST or c["type"] not in SIG:
            raise SystemExit(p["id"] + ": unmapped cable " + repr(c))
        cables.append("{" + ", ".join((SRC[c["from"]], DST[c["to"]], SIG[c["type"]], f(c["amount"]), "true")) + "}")
    while len(cables) < 12:
        cables.append("{0}")
    lines.append("  {")
    lines.append(f'    .name = "{p["name"]}", .poly = {str(bool(q["poly"])).lower()}, .octave = {int(q["octave"])}, .master = {f(q["master"])},')
    lines.append("    .wave = {" + ", ".join(WAVE[int(x)] for x in q["wave"]) + "},")
    for key, field in (("baseHz","base_hz"),("fine","fine_cents"),("pw","pulse_width"),("fmIndex","fm_index"),("mix","mix")):
        lines.append("    ." + field + " = {" + ", ".join(f(x) for x in q[key]) + "},")
    lines.append(f'    .noise_mix = {f(q["noiseMix"])}, .noise_mode = {NOISE[int(q["noise"])]},')
    lines.append(f'    .lfo_hz = {f(q["lfoHz"])}, .lfo_wave = {int(q["lfoWave"])}, .lfo_pitch = {f(q["lfoPitch"])}, .lfo_amp = {f(q["lfoAmp"])},')
    lines.append(f'    .attack = {f(q["attack"])}, .decay = {f(q["decay"])}, .sustain = {f(q["sustain"])}, .release = {f(q["release"])},')
    lines.append(f'    .cutoff = {f(q["cutoff"])}, .resonance = {f(q["res"])}, .vca_exponential = {str(bool(q["vcaExp"])).lower()}, .vca_gain = {f(q["vcaGain"])}, .glide = {f(q["glide"])},')
    lines.append(f'    .env_model = {int(q.get("envModel", 0))}, .eg_a = {eg(q, "egA")}, .eg_b = {eg(q, "egB")},')
    lines.append(f'    .cable_count = {len(p.get("cables", []))}, .cables = {{' + ", ".join(cables) + "}")
    lines.append("  },")
lines.append("};")
lines.append('static const char *const native_preset_ids[17] = {' + ", ".join('"' + p["id"] + '"' for p in patches) + "};")
output.write_text("\n".join(lines) + "\n", encoding="utf-8")
