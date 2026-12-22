// Three original System 55-inspired validation fixtures. Not copies of factory presets.
export const M55_V1_2_FIXTURES = Object.freeze([
  {
    id: "fixture_classic_lead", name: "Classic Lead", schemaVersion: 1,
    modules: [
      { id: "kbd", type: "951_KBD" }, { id: "vco1", type: "921B_VCO" },
      { id: "eg1", type: "911_EG", params: { attack: 0.02, decay: 0.22, sustain: 0.68, release: 0.3 } },
      { id: "vcf1", type: "904A_VCF" }, { id: "vca1", type: "902_VCA" }, { id: "out", type: "OUT_BUS" },
    ],
    routes: [
      { id: "r1", routeClass: "PATCH_CABLE", srcMod: "kbd", srcPort: "out_pitch_cv", dstMod: "vco1", dstPort: "in_pitch_cv" },
      { id: "r2", routeClass: "PATCH_CABLE", srcMod: "kbd", srcPort: "out_gate", dstMod: "eg1", dstPort: "in_gate" },
      { id: "r3", routeClass: "PATCH_CABLE", srcMod: "vco1", srcPort: "out_saw", dstMod: "vcf1", dstPort: "in_audio" },
      { id: "r4", routeClass: "PATCH_CABLE", srcMod: "eg1", srcPort: "out_cv", dstMod: "vca1", dstPort: "in_cv_ctl" },
      { id: "r5", routeClass: "PATCH_CABLE", srcMod: "vcf1", srcPort: "out_audio", dstMod: "vca1", dstPort: "in_audio" },
      { id: "r6", routeClass: "PATCH_CABLE", srcMod: "vca1", srcPort: "out_audio", dstMod: "out", dstPort: "in_audio" },
    ],
  },
  {
    id: "fixture_popcorn_study", name: "Popcorn Study", schemaVersion: 1,
    modules: [
      { id: "kbd", type: "951_KBD" }, { id: "vco1", type: "921B_VCO" },
      { id: "noise", type: "903A_NOISE" }, { id: "mix", type: "984_MIXER" },
      { id: "eg1", type: "911_EG", params: { attack: 0.003, decay: 0.12, sustain: 0.08, release: 0.09 } },
      { id: "vcf1", type: "904A_VCF" }, { id: "vca1", type: "902_VCA" }, { id: "out", type: "OUT_BUS" },
    ],
    routes: [
      { id: "p1", routeClass: "PATCH_CABLE", srcMod: "kbd", srcPort: "out_pitch_cv", dstMod: "vco1", dstPort: "in_pitch_cv" },
      { id: "p2", routeClass: "PATCH_CABLE", srcMod: "vco1", srcPort: "out_pulse", dstMod: "mix", dstPort: "in_1" },
      { id: "p3", routeClass: "PATCH_CABLE", srcMod: "noise", srcPort: "out_white", dstMod: "mix", dstPort: "in_2" },
      { id: "p4", routeClass: "PATCH_CABLE", srcMod: "mix", srcPort: "out_audio", dstMod: "vcf1", dstPort: "in_audio" },
      { id: "p5", routeClass: "PATCH_CABLE", srcMod: "kbd", srcPort: "out_gate", dstMod: "eg1", dstPort: "in_gate" },
      { id: "p6", routeClass: "PATCH_CABLE", srcMod: "eg1", srcPort: "out_cv", dstMod: "vcf1", dstPort: "in_cv_cutoff", coupling: "EXPONENTIAL", amount: 0.18 },
      { id: "p7", routeClass: "PATCH_CABLE", srcMod: "vcf1", srcPort: "out_audio", dstMod: "vca1", dstPort: "in_audio" },
      { id: "p8", routeClass: "PATCH_CABLE", srcMod: "eg1", srcPort: "out_cv", dstMod: "vca1", dstPort: "in_cv_ctl" },
      { id: "p9", routeClass: "PATCH_CABLE", srcMod: "vca1", srcPort: "out_audio", dstMod: "out", dstPort: "in_audio" },
    ],
  },
  {
    id: "fixture_luckyman_seq", name: "Lucky Man Sequence Study", schemaVersion: 1,
    modules: [
      { id: "seq", type: "960_SEQ" }, { id: "vco1", type: "921B_VCO" },
      { id: "eg1", type: "911_EG" }, { id: "vcf1", type: "904A_VCF" },
      { id: "vca1", type: "902_VCA" }, { id: "out", type: "OUT_BUS" },
    ],
    routes: [
      { id: "l1", routeClass: "PATCH_CABLE", srcMod: "seq", srcPort: "out_cv_a", dstMod: "vco1", dstPort: "in_pitch_cv" },
      { id: "l2", routeClass: "PATCH_CABLE", srcMod: "seq", srcPort: "out_gate", dstMod: "eg1", dstPort: "in_gate" },
      { id: "l3", routeClass: "PATCH_CABLE", srcMod: "vco1", srcPort: "out_saw", dstMod: "vcf1", dstPort: "in_audio" },
      { id: "l4", routeClass: "PATCH_CABLE", srcMod: "eg1", srcPort: "out_cv", dstMod: "vcf1", dstPort: "in_cv_cutoff", coupling: "EXPONENTIAL", amount: 0.25 },
      { id: "l5", routeClass: "PATCH_CABLE", srcMod: "vcf1", srcPort: "out_audio", dstMod: "vca1", dstPort: "in_audio" },
      { id: "l6", routeClass: "PATCH_CABLE", srcMod: "eg1", srcPort: "out_cv", dstMod: "vca1", dstPort: "in_cv_ctl" },
      { id: "l7", routeClass: "PATCH_CABLE", srcMod: "vca1", srcPort: "out_audio", dstMod: "out", dstPort: "in_audio" },
    ],
  },
]);
