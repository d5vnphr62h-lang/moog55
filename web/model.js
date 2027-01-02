/* M55 model – ONE description of a patch that both the audio engine and the LCD use.
 *
 *   patch JSON (patches/*.json)  --toEngine()-->  M55.Engine patch      (what you hear)
 *                                --connections()--> list of cables       (what the LCD draws)
 *
 * connections() is DERIVED from the same fields toEngine() reads, so a cable on the screen exists iff the
 * engine does something with it. tests/patches.test.js proves that by muting every drawn cable.
 * Runs in the browser (global M55MODEL) and in Node (module.exports).
 */
'use strict';
const M55MODEL = (() => {
  const E = (typeof M55 !== 'undefined') ? M55 : require('./m55-worklet.js');
  const { SRC, DST, SIG } = E;

  /* ---------- modules: grid position on the LCD, Moog model number ---------- */
  const MODULES = {
    KBD:  { name: 'KEYBOARD',  type: '950',  col: 0, row: 0 },
    SEQ:  { name: 'PATTERN SEQ', type: 'FM1*', col: 0, row: 1 },   /* digital 16-step pattern sequencer, NOT the 960 */
    S960: { name: 'SEQ 960',   type: '960',  col: 0, row: 3 },
    ARP:  { name: 'ARPEGGIO',  type: 'ARP*', col: 0, row: 2 },   /* * not a System 55 module (FM-1 style addition) */
    VCO1: { name: 'OSC 1',     type: '921B', col: 1, row: 0 },
    VCO2: { name: 'OSC 2',     type: '921B', col: 1, row: 1 },
    VCO3: { name: 'OSC 3',     type: '921B', col: 1, row: 2 },
    NOISE:{ name: 'NOISE',     type: '903A', col: 1, row: 3 },
    MIX:  { name: 'MIXER',     type: '984',  col: 2, row: 1 },
    LFO:  { name: 'LFO',       type: '921LF', col: 3, row: 0 },   /* a 921 in its low range; not a separate System 55 module */
    VCF:  { name: 'FILTER',    type: '904A', col: 3, row: 1 },
    EG:   { name: 'ENV MODE',  type: '911*', col: 3, row: 2 },   /* legacy ADSR / dual 911 selector */
    EGA:  { name: 'ENVELOPE A', type: '911', col: 2, row: 2 },
    EGB:  { name: 'ENVELOPE B', type: '911', col: 4, row: 0 },
    VCA:  { name: 'AMP',       type: '902',  col: 4, row: 1 },
    FX:   { name: 'REVERB/FX', type: 'FX*',  col: 4, row: 2 },
    OUT:  { name: 'OUTPUT',    type: 'OUT',  col: 4, row: 3 },
  };
  const MODULE_ORDER = ['VCO1', 'VCO2', 'VCO3', 'NOISE', 'MIX', 'VCF', 'EG', 'EGA', 'EGB', 'LFO', 'VCA', 'FX', 'KBD', 'SEQ', 'S960', 'ARP', 'OUT'];

  /* ---------- patch-cable endpoints -> engine ids (these are the ONLY patchable cables) ---------- */
  const SRC_MAP = { 'VCO1.OUT': SRC.VCO1, 'VCO2.OUT': SRC.VCO2, 'VCO3.OUT': SRC.VCO3, 'LFO.OUT': SRC.LFO,
                    'EG.OUT': SRC.EG1, 'EGA.OUT': SRC.EG1, 'EGB.OUT': SRC.EG2,
                    'NOISE.OUT': SRC.NOISE, 'VCF.OUT': SRC.VCF, 'EG.TRIG': SRC.TRIG1,
                    'EGA.TRIG': SRC.TRIG1, 'EGB.TRIG': SRC.TRIG1,
                    'S960.CV2': SRC.EXT1, 'S960.CV3': SRC.EXT2 };   /* 960 rows 2 and 3 as control voltages */
  const DST_MAP = { 'VCO1.CV': DST.VCO1_1V, 'VCO1.FM': DST.VCO1_FM, 'VCO2.CV': DST.VCO2_1V, 'VCO2.FM': DST.VCO2_FM, 'VCO3.CV': DST.VCO3_1V, 'VCO3.FM': DST.VCO3_FM,
                    'VCO1.PW': DST.VCO1_PWM, 'VCO2.PW': DST.VCO2_PWM, 'VCO3.PW': DST.VCO3_PWM,
                    'VCO2.SYNC': DST.VCO2_SYNC, 'VCO3.SYNC': DST.VCO3_SYNC,
                    'VCF.CV': DST.VCF_CUT, 'VCA.CV': DST.VCA, 'LFO.RATE': DST.LFO_RATE };
  const TYPE_MAP = { AUDIO: SIG.AUDIO, CV: SIG.CV, GATE: SIG.GATE, TRIGGER: SIG.TRIGGER };
  const TYPE_NAME = ['AUDIO', 'CV', 'GATE', 'TRIGGER'];

  /* ---------- parameters: one table drives knobs, LCD read-outs, macros and tests ---------- */
  const P = {};
  const def = (key, o) => { P[key] = Object.assign({ key, kind: 'lin', step: 0.01 }, o); };
  const fx = (n, d) => n.toFixed(d);
  const findCable = (p, f, t) => p.cables.find(c => c.from === f && c.to === t);
  function cableGet(p, f, t) { const c = findCable(p, f, t); return c ? c.amount : 0; }
  function cableSet(p, f, t, a, type) {
    let c = findCable(p, f, t);
    if (!c) { if (a === 0) return; c = { from: f, to: t, type: type || 'CV', amount: 0 }; p.cables.push(c); }
    c.amount = a;
  }
  function cableRemove(p, f, t) {
    const index = p.cables.findIndex(c => c.from === f && c.to === t);
    if (index < 0) return false;
    p.cables.splice(index, 1);
    return true;
  }
  /* ---------- validated patch-editor graph operations ---------- */
  function cableTypeFor(from, to) {
    if (!Object.prototype.hasOwnProperty.call(SRC_MAP, from) || !Object.prototype.hasOwnProperty.call(DST_MAP, to)) return null;
    const type = E.cableType(SRC_MAP[from], DST_MAP[to]);
    if (!Number.isInteger(type) || !E.cableCompatible(SRC_MAP[from], DST_MAP[to], type)) return null;
    return TYPE_NAME[type] || null;
  }
  function sourceEndpoints(patch, ctl) {
    ctl = ctl || {};
    return Object.keys(SRC_MAP).filter(from => {
      if (from.startsWith('S960.') && ctl.seqKind !== '960' && !ctl.S960) return false;
      return true;
    });
  }
  function destinationEndpoints() { return Object.keys(DST_MAP); }
  function addCable(patch, from, to, amount) {
    if (!patch || !Array.isArray(patch.cables)) return { ok: false, reason: 'invalid-patch' };
    const type = cableTypeFor(from, to);
    if (!type) return { ok: false, reason: 'incompatible' };
    if (patch.cables.some(c => c.from === from && c.to === to)) return { ok: false, reason: 'exists' };
    if (patch.cables.length >= E.MAX_CABLES) return { ok: false, reason: 'full' };
    const value = Number.isFinite(amount) ? Math.max(-1, Math.min(1, amount)) : 0.5;
    const cable = { from, to, type, amount: value };
    const candidate = JSON.parse(JSON.stringify(patch));
    candidate.cables.push(cable);
    if (!E.cableCompatible(SRC_MAP[from], DST_MAP[to], TYPE_MAP[type])) return { ok: false, reason: 'incompatible' };
    patch.cables.push(cable);
    return { ok: true, cable };
  }
  function removePatchCable(patch, cable) {
    if (!cable || cable.kind !== 'patch') return false;
    return cableRemove(patch, cable.from, cable.to);
  }
  const WAVES = ['SIN', 'TRI', 'SAW', 'PUL'];
  for (let n = 0; n < 3; n++) {
    const k = 'vco' + (n + 1), m = 'VCO' + (n + 1);
    def(k + '.wave',  { label: 'WAVE',  mod: m, kind: 'enum', labels: WAVES, min: 0, max: 3, get: s => s.patch.params.wave[n], set: (s, v) => { s.patch.params.wave[n] = v; } });
    def(k + '.range', { label: 'RANGE', mod: m, kind: 'int', min: -2, max: 2, get: s => Math.round(Math.log2(s.patch.params.baseHz[n] / 440)), set: (s, v) => { s.patch.params.baseHz[n] = 440 * Math.pow(2, v); }, fmt: v => (v > 0 ? '+' : '') + v + ' OCT' });
    def(k + '.fine',  { label: 'FINE',  mod: m, min: -100, max: 100, step: 1, get: s => s.patch.params.fine[n], set: (s, v) => { s.patch.params.fine[n] = v; }, fmt: v => (v > 0 ? '+' : '') + Math.round(v) + 'c' });
    def(k + '.pw',    { label: 'PW',    mod: m, min: 0.05, max: 0.95, get: s => s.patch.params.pw[n], set: (s, v) => { s.patch.params.pw[n] = v; }, fmt: v => Math.round(v * 100) + '%' });
    def(k + '.fm',    { label: 'FM IN', mod: m, min: 0, max: 8, get: s => s.patch.params.fmIndex[n], set: (s, v) => { s.patch.params.fmIndex[n] = v; }, fmt: v => fx(v, 2) });
    def(k + '.level', { label: 'LEVEL', mod: 'MIX', min: 0, max: 2, get: s => s.patch.params.mix[n], set: (s, v) => { s.patch.params.mix[n] = v; }, fmt: v => Math.round(v * 100) + '%' });
  }
  def('noise.level', { label: 'NOISE', mod: 'MIX', min: 0, max: 2, get: s => s.patch.params.noiseMix, set: (s, v) => { s.patch.params.noiseMix = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('noise.color', { label: 'COLOR', mod: 'NOISE', kind: 'enum', labels: ['WHITE', 'PINK'], min: 0, max: 1, get: s => s.patch.params.noise, set: (s, v) => { s.patch.params.noise = v; } });
  def('vcf.cutoff', { label: 'CUTOFF', mod: 'VCF', kind: 'log', min: 20, max: 18000, get: s => s.patch.params.cutoff, set: (s, v) => { s.patch.params.cutoff = v; }, fmt: v => v >= 1000 ? fx(v / 1000, 1) + 'k' : Math.round(v) + '' });
  def('vcf.res',    { label: 'RES',    mod: 'VCF', min: 0, max: 0.96, get: s => s.patch.params.res, set: (s, v) => { s.patch.params.res = v; }, fmt: v => Math.round(v / 0.96 * 100) + '%' });
  def('vcf.env',    { label: 'EG>VCF', mod: 'VCF', min: -1, max: 1, get: s => cableGet(s.patch, 'EG.OUT', 'VCF.CV'), set: (s, v) => cableSet(s.patch, 'EG.OUT', 'VCF.CV', v, 'CV'), fmt: signed });
  def('vcf.lfo',    { label: 'LFO>VCF', mod: 'VCF', min: -1, max: 1, get: s => cableGet(s.patch, 'LFO.OUT', 'VCF.CV'), set: (s, v) => cableSet(s.patch, 'LFO.OUT', 'VCF.CV', v, 'CV'), fmt: signed });
  def('vca.gain',   { label: 'LEVEL',  mod: 'VCA', min: 0, max: 2, get: s => s.patch.params.vcaGain, set: (s, v) => { s.patch.params.vcaGain = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('vca.curve',  { label: 'CURVE',  mod: 'VCA', kind: 'enum', labels: ['LIN', 'EXP'], min: 0, max: 1, get: s => s.patch.params.vcaExp ? 1 : 0, set: (s, v) => { s.patch.params.vcaExp = !!v; } });
  const legacyEg = p => ({ delay: 0, attack: p.attack, decay: p.decay, sustain: p.sustain, release: p.release });
  const readEg = (s, which, field) => {
    const p = s.patch.params, eg = p[which] || legacyEg(p);
    return eg[field] === undefined ? (field === 'delay' ? 0 : p[field]) : eg[field];
  };
  const writeEg = (s, which, field, value) => {
    const p = s.patch.params;
    if (!p[which]) p[which] = legacyEg(p);
    p[which][field] = value;
    p.envModel = 1;
  };
  def('eg.model', { label: 'MODEL', mod: 'EG', kind: 'enum', labels: ['ADSR', '911 A/B'], min: 0, max: 1,
    get: s => s.patch.params.envModel === 1 ? 1 : 0,
    set: (s, v) => { const p = s.patch.params; p.envModel = v ? 1 : 0; if (p.envModel === 1) { if (!p.egA) p.egA = legacyEg(p); if (!p.egB) p.egB = legacyEg(p); } } });
  def('eg.a', { label: 'ATTACK',  mod: 'EG', kind: 'log', min: 0.0005, max: 10, get: s => s.patch.params.attack,  set: (s, v) => { s.patch.params.envModel = 0; s.patch.params.attack = v; },  fmt: secs });
  def('eg.d', { label: 'DECAY',   mod: 'EG', kind: 'log', min: 0.001,  max: 10, get: s => s.patch.params.decay,   set: (s, v) => { s.patch.params.envModel = 0; s.patch.params.decay = v; },   fmt: secs });
  def('eg.s', { label: 'SUSTAIN', mod: 'EG', min: 0, max: 1,                     get: s => s.patch.params.sustain, set: (s, v) => { s.patch.params.envModel = 0; s.patch.params.sustain = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('eg.r', { label: 'RELEASE', mod: 'EG', kind: 'log', min: 0.001,  max: 10, get: s => s.patch.params.release, set: (s, v) => { s.patch.params.envModel = 0; s.patch.params.release = v; }, fmt: secs });
  for (const [which, mod, prefix] of [['egA', 'EGA', 'ega'], ['egB', 'EGB', 'egb']]) {
    def(prefix + '.delay',   { label: 'DELAY',   mod, kind: 'log', min: 0.001, max: 10, get: s => readEg(s, which, 'delay'),   set: (s, v) => writeEg(s, which, 'delay', v), fmt: secs });
    def(prefix + '.attack',  { label: 'ATTACK',  mod, kind: 'log', min: 0.001, max: 10, get: s => readEg(s, which, 'attack'),  set: (s, v) => writeEg(s, which, 'attack', v), fmt: secs });
    def(prefix + '.decay',   { label: 'DECAY',   mod, kind: 'log', min: 0.001, max: 10, get: s => readEg(s, which, 'decay'),   set: (s, v) => writeEg(s, which, 'decay', v), fmt: secs });
    def(prefix + '.sustain', { label: 'SUSTAIN', mod, min: 0, max: 1, get: s => readEg(s, which, 'sustain'), set: (s, v) => writeEg(s, which, 'sustain', v), fmt: v => Math.round(v * 100) + '%' });
    def(prefix + '.release', { label: 'RELEASE', mod, kind: 'log', min: 0.001, max: 10, get: s => readEg(s, which, 'release'), set: (s, v) => writeEg(s, which, 'release', v), fmt: secs });
  }
  def('lfo.wave', { label: 'WAVE',  mod: 'LFO', kind: 'enum', labels: ['SIN', 'TRI', 'SAW', 'SQR'], min: 0, max: 3, get: s => s.patch.params.lfoWave, set: (s, v) => { s.patch.params.lfoWave = v; } });
  def('lfo.rate', { label: 'RATE',  mod: 'LFO', kind: 'log', min: 0.01, max: 30, get: s => s.patch.params.lfoHz, set: (s, v) => { s.patch.params.lfoHz = v; }, fmt: v => fx(v, v < 10 ? 2 : 1) + 'Hz' });
  def('lfo.pmd',  { label: 'PMD>VCO', mod: 'LFO', min: 0, max: 2, get: s => s.patch.params.lfoPitch, set: (s, v) => { s.patch.params.lfoPitch = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('lfo.amd',  { label: 'AMD>VCA', mod: 'LFO', min: 0, max: 2, get: s => s.patch.params.lfoAmp,   set: (s, v) => { s.patch.params.lfoAmp = v; },   fmt: v => Math.round(v * 100) + '%' });
  P['vca.lfo'] = Object.assign({}, P['lfo.amd'], { key: 'vca.lfo', label: 'LFO>VCA', mod: 'VCA' });
  def('kbd.glide', { label: 'GLIDE', mod: 'KBD', min: 0, max: 5, get: s => s.patch.params.glide, set: (s, v) => { s.patch.params.glide = v; }, fmt: v => v < 0.005 ? 'OFF' : secs(v) });
  def('kbd.mode',  { label: 'MODE',  mod: 'KBD', kind: 'enum', labels: ['MONO', 'POLY'], min: 0, max: 1, get: s => s.patch.params.poly ? 1 : 0, set: (s, v) => { s.patch.params.poly = !!v; } });
  def('kbd.octave',{ label: 'OCTAVE', mod: 'KBD', kind: 'int', min: -3, max: 3, get: s => s.patch.params.octave, set: (s, v) => { s.patch.params.octave = v; }, fmt: v => (v > 0 ? '+' : '') + v });
  def('out.master',{ label: 'LEVEL', mod: 'OUT', min: 0, max: 1.5, get: s => s.patch.params.master, set: (s, v) => { s.patch.params.master = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('fx.rev.mix',   { label: 'REV MIX', mod: 'FX', min: 0, max: 1, get: s => s.patch.fx.rev.mix, set: (s, v) => { s.patch.fx.rev.mix = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('fx.rev.decay', { label: 'REV TIME', mod: 'FX', kind: 'log', min: 0.3, max: 6, get: s => s.patch.fx.rev.decay, set: (s, v) => { s.patch.fx.rev.decay = v; }, fmt: secs });
  def('fx.dly.mix',   { label: 'DLY MIX', mod: 'FX', min: 0, max: 1, get: s => s.patch.fx.dly.mix, set: (s, v) => { s.patch.fx.dly.mix = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('fx.dly.time',  { label: 'DLY TIME', mod: 'FX', min: 0.05, max: 1, get: s => s.patch.fx.dly.time, set: (s, v) => { s.patch.fx.dly.time = v; }, fmt: secs });
  def('fx.dly.fb',    { label: 'DLY FB', mod: 'FX', min: 0, max: 0.9, get: s => s.patch.fx.dly.fb, set: (s, v) => { s.patch.fx.dly.fb = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('fx.drive',     { label: 'DRIVE', mod: 'FX', min: 0, max: 1, get: s => s.patch.fx.drive, set: (s, v) => { s.patch.fx.drive = v; }, fmt: v => Math.round(v * 100) + '%' });
  /* sequencer / arpeggiator (stored in the patch, played by transport.js) */
  const RATES = ['1/8', '1/16', '1/32'];
  const ARP_MODES = ['UP', 'DOWN', 'INCL', 'EXCL', 'RAND', 'ORDER', 'REPEAT'];
  def('seq.bpm',   { label: 'TEMPO', mod: 'SEQ', kind: 'int', min: 30, max: 300, get: s => s.patch.seq.bpm, set: (s, v) => { s.patch.seq.bpm = v; } });
  def('seq.rate',  { label: 'RATE',  mod: 'SEQ', kind: 'enum', labels: RATES, min: 0, max: 2, get: s => RATES.indexOf(s.patch.seq.rate), set: (s, v) => { s.patch.seq.rate = RATES[v]; } });
  def('seq.gate',  { label: 'GATE',  mod: 'SEQ', min: 0.2, max: 1, get: s => s.patch.seq.gate, set: (s, v) => { s.patch.seq.gate = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('seq.swing', { label: 'SWING', mod: 'SEQ', min: 50, max: 75, step: 1, get: s => s.patch.seq.swing, set: (s, v) => { s.patch.seq.swing = v; }, fmt: v => Math.round(v) + '%' });
  const cp = (s) => s.patch.seq.patterns[s.patch.seq.pat];
  def('seq.len',   { label: 'LENGTH', mod: 'SEQ', kind: 'int', min: 1, max: 16, get: s => cp(s).len, set: (s, v) => { cp(s).len = v; } });
  def('seq.pat',   { label: 'PATTERN', mod: 'SEQ', kind: 'int', min: 1, max: 16, get: s => s.patch.seq.pat + 1, set: (s, v) => { s.patch.seq.pat = v - 1; } });
  def('seq.note',  { label: 'NOTE',  mod: 'SEQ', kind: 'int', min: 24, max: 96, get: s => cp(s).steps[s.step].n, set: (s, v) => { cp(s).steps[s.step].n = v; }, fmt: noteName });
  def('seq.on',    { label: 'STEP',  mod: 'SEQ', kind: 'enum', labels: ['REST', 'ON'], min: 0, max: 1, get: s => cp(s).steps[s.step].g ? 1 : 0, set: (s, v) => { cp(s).steps[s.step].g = v; } });
  def('seq.acc',   { label: 'ACCENT', mod: 'SEQ', kind: 'enum', labels: ['-', 'ACC'], min: 0, max: 1, get: s => cp(s).steps[s.step].a ? 1 : 0, set: (s, v) => { cp(s).steps[s.step].a = v; } });
  /* Moog 960 mode: 3 rows x 8 stages, 2/4/8 V ranges, NORMAL/SKIP/STOP, 962-style chaining to 24 stages, row 3 as timing */
  const c9 = (s) => s.s960 || s.patch.s960, RANGES = [2, 4, 8], STAGES = ['NORMAL', 'SKIP', 'STOP', 'REST'];
  def('seq.kind',  { label: 'SEQ TYPE', mod: 'SEQ', kind: 'enum', labels: ['FM1 PAT', 'MOOG 960'], min: 0, max: 1, get: s => (s.seqKind || (s.patch.seq.kind === '960' ? '960' : 'pattern')) === '960' ? 1 : 0, set: (s, v) => { s.seqKind = v ? '960' : 'pattern'; } });
  def('s960.val',   { label: 'CV', mod: 'S960', min: 0, max: 8, get: s => c9(s).rows[s.row || 0][s.step], set: (s, v) => { c9(s).rows[s.row || 0][s.step] = Math.min(c9(s).ranges[s.row || 0], Math.round(v * 12) / 12); }, fmt: v => v.toFixed(2) + 'V' });
  def('s960.stage', { label: 'STAGE', mod: 'S960', kind: 'enum', labels: STAGES, min: 0, max: 3, get: s => c9(s).stage[s.step], set: (s, v) => { c9(s).stage[s.step] = v; } });
  def('s960.range', { label: 'RANGE', mod: 'S960', kind: 'enum', labels: ['2V', '4V', '8V'], min: 0, max: 2, get: s => RANGES.indexOf(c9(s).ranges[s.row || 0]), set: (s, v) => { const r = s.row || 0; c9(s).ranges[r] = RANGES[v]; c9(s).rows[r] = c9(s).rows[r].map(x => Math.min(x, RANGES[v])); } });
  def('s960.chain', { label: 'CHAIN', mod: 'S960', kind: 'int', min: 1, max: 3, get: s => c9(s).chain, set: (s, v) => { c9(s).chain = v; }, fmt: v => (8 * v) + ' ST' });
  def('s960.clock', { label: 'CLOCK', mod: 'S960', kind: 'log', min: 0.1, max: 20, get: s => c9(s).clock, set: (s, v) => { c9(s).clock = v; }, fmt: v => v.toFixed(v < 10 ? 2 : 1) + 'Hz' });
  def('s960.gate',  { label: 'GATE', mod: 'S960', min: 0.1, max: 1, get: s => c9(s).gate, set: (s, v) => { c9(s).gate = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('s960.root',  { label: '0 V =', mod: 'S960', kind: 'int', min: 24, max: 72, get: s => c9(s).root, set: (s, v) => { c9(s).root = v; }, fmt: noteName });
  def('s960.r3t',   { label: 'ROW3 TIME', mod: 'S960', kind: 'enum', labels: ['OFF', 'ON'], min: 0, max: 1, get: s => c9(s).r3t ? 1 : 0, set: (s, v) => { c9(s).r3t = !!v; } });
  def('arp.on',    { label: 'ARP',   mod: 'ARP', kind: 'enum', labels: ['OFF', 'ON'], min: 0, max: 1, get: s => s.patch.arp.on ? 1 : 0, set: (s, v) => { s.patch.arp.on = !!v; } });
  def('arp.mode',  { label: 'MODE',  mod: 'ARP', kind: 'enum', labels: ARP_MODES, min: 0, max: 6, get: s => ARP_MODES.indexOf(s.patch.arp.mode), set: (s, v) => { s.patch.arp.mode = ARP_MODES[v]; } });
  def('arp.oct',   { label: 'OCTAVES', mod: 'ARP', kind: 'int', min: 1, max: 4, get: s => s.patch.arp.oct, set: (s, v) => { s.patch.arp.oct = v; } });
  def('arp.rate',  { label: 'RATE',  mod: 'ARP', kind: 'enum', labels: RATES, min: 0, max: 2, get: s => RATES.indexOf(s.patch.arp.rate), set: (s, v) => { s.patch.arp.rate = RATES[v]; } });
  def('arp.gate',  { label: 'GATE',  mod: 'ARP', min: 0.2, max: 1, get: s => s.patch.arp.gate, set: (s, v) => { s.patch.arp.gate = v; }, fmt: v => Math.round(v * 100) + '%' });
  def('arp.swing', { label: 'SWING', mod: 'ARP', min: 50, max: 75, step: 1, get: s => s.patch.arp.swing, set: (s, v) => { s.patch.arp.swing = v; }, fmt: v => Math.round(v) + '%' });
  def('arp.bpm',   { label: 'TEMPO', mod: 'ARP', kind: 'int', min: 30, max: 300, get: s => s.patch.arp.bpm, set: (s, v) => { s.patch.arp.bpm = v; } });
  def('arp.latch', { label: 'LATCH', mod: 'ARP', kind: 'enum', labels: ['OFF', 'ON'], min: 0, max: 1, get: s => s.patch.arp.latch ? 1 : 0, set: (s, v) => { s.patch.arp.latch = !!v; } });
  /* any patch cable can be addressed as 'cable:FROM>TO' */
  function cableParam(from, to) {
    const key = `cable:${from}>${to}`;
    if (!P[key]) def(key, { label: from.split('.')[0] + '>' + to.replace('.', ' '), mod: to.split('.')[0], min: -1, max: 1, get: s => cableGet(s.patch, from, to), set: (s, v) => cableSet(s.patch, from, to, v), fmt: signed });
    return P[key];
  }
  function signed(v) { return (v > 0 ? '+' : '') + Math.round(v * 100) + '%'; }
  function secs(v) { return v < 1 ? Math.round(v * 1000) + 'ms' : fx(v, v < 10 ? 2 : 1) + 's'; }
  function noteName(n) { return ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][n % 12] + (Math.floor(n / 12) - 1); }

  /* normalised <-> value for knobs */
  function toNorm(d, v) {
    if (d.kind === 'log') return (Math.log(v) - Math.log(d.min)) / (Math.log(d.max) - Math.log(d.min));
    return (v - d.min) / (d.max - d.min);
  }
  function fromNorm(d, n) {
    n = Math.min(1, Math.max(0, n));
    let v = d.kind === 'log' ? Math.exp(Math.log(d.min) + n * (Math.log(d.max) - Math.log(d.min))) : d.min + n * (d.max - d.min);
    if (d.kind === 'int' || d.kind === 'enum' || d.kind === 'bool') v = Math.round(v);
    return v;
  }
  function format(d, v) {
    if (d.kind === 'enum') return d.labels[v] || String(v);
    if (d.fmt) return d.fmt(v);
    return String(d.kind === 'int' ? v : Math.round(v * 100) / 100);
  }

  /* ---------- module pages for the EDIT mode: 4 parameters per page ---------- */
  const PAGES = {
    VCO1: [['vco1.wave', 'vco1.range', 'vco1.fine', 'vco1.level'], ['vco1.pw', 'vco1.fm']],
    VCO2: [['vco2.wave', 'vco2.range', 'vco2.fine', 'vco2.level'], ['vco2.pw', 'vco2.fm']],
    VCO3: [['vco3.wave', 'vco3.range', 'vco3.fine', 'vco3.level'], ['vco3.pw', 'vco3.fm']],
    NOISE: [['noise.level', 'noise.color']],
    MIX: [['vco1.level', 'vco2.level', 'vco3.level', 'noise.level']],
    VCF: [['vcf.cutoff', 'vcf.res', 'vcf.env', 'vcf.lfo']],
    EG: [['eg.model', 'eg.a', 'eg.d', 'eg.s'], ['eg.r']],
    EGA: [['ega.delay', 'ega.attack', 'ega.decay', 'ega.sustain'], ['ega.release']],
    EGB: [['egb.delay', 'egb.attack', 'egb.decay', 'egb.sustain'], ['egb.release']],
    LFO: [['lfo.wave', 'lfo.rate', 'lfo.pmd', 'lfo.amd']],
    VCA: [['vca.gain', 'vca.curve', 'vca.lfo']],
    FX: [['fx.rev.mix', 'fx.rev.decay', 'fx.dly.mix', 'fx.dly.time'], ['fx.dly.fb', 'fx.drive']],
    KBD: [['kbd.glide', 'kbd.mode', 'kbd.octave']],
    OUT: [['out.master']],
    SEQ: [['seq.note', 'seq.on', 'seq.acc', 'seq.len'], ['seq.bpm', 'seq.rate', 'seq.gate', 'seq.swing']],
    S960: [['s960.val', 's960.stage', 's960.range', 's960.chain'], ['s960.clock', 's960.gate', 's960.root', 's960.r3t']],
    ARP: [['arp.mode', 'arp.oct', 'arp.rate', 'arp.on'], ['arp.gate', 'arp.swing', 'arp.bpm', 'arp.latch']],
  };
  /* pages of a module = its fixed pages + every patch cable that ends in or starts at it (4 per page) */
  function pagesFor(patch, mod) {
    const pages = (PAGES[mod] || []).map(pg => pg.slice());
    const cs = patch.cables.filter(c => {
      const fromMod = patch.params.envModel === 1 && c.from === 'EG.OUT' ? 'EGA' : c.from.split('.')[0];
      return c.to.split('.')[0] === mod || fromMod === mod;
    }).filter(c => !(c.from === 'EG.OUT' && c.to === 'VCF.CV') && !(c.from === 'LFO.OUT' && c.to === 'VCF.CV'))
      .map(c => { cableParam(c.from, c.to); return `cable:${c.from}>${c.to}`; });
    for (let i = 0; i < cs.length; i += 4) pages.push(cs.slice(i, i + 4));
    return pages;
  }

  /* ---------- engine patch (what the DSP runs) ---------- */
  function toEngine(patch) {
    const e = JSON.parse(JSON.stringify(patch.params));
    e.name = patch.firmwareNameCandidate || patch.name;
    e.cables = [];
    for (const c of patch.cables) {
      if (!(c.amount !== 0)) continue;
      e.cables.push({ src: SRC_MAP[c.from], dst: DST_MAP[c.to], type: TYPE_MAP[c.type], amount: c.amount, enabled: true });
    }
    return e;
  }

  /* ---------- every cable the LCD may draw, derived from the same data ---------- */
  function connections(patch, ctl) {
    ctl = ctl || {};
    const p = patch.params, out = [];
    const add = (from, to, type, kind, amount, live) => out.push({ from, to, type, kind, amount: amount == null ? 1 : amount, live: live || 'audio' });
    for (let n = 0; n < 3; n++) if (p.mix[n] > 0) add(`VCO${n + 1}.OUT`, 'MIX.IN', 'AUDIO', 'normal', p.mix[n], 'audio');
    if (p.noiseMix > 0) add('NOISE.OUT', 'MIX.IN', 'AUDIO', 'normal', Math.min(1, p.noiseMix), 'audio');
    add('MIX.OUT', 'VCF.IN', 'AUDIO', 'normal', 1, 'audio');
    add('VCF.OUT', 'VCA.IN', 'AUDIO', 'normal', 1, 'audio');
    if (p.envModel === 1) add('EGB.OUT', 'VCA.CV', 'CV', 'normal', 1, 'env');
    else add('EG.OUT', 'VCA.CV', 'CV', 'normal', p.vcaGain, 'env');
    const fxOn = patch.fx.rev.mix > 0 || patch.fx.dly.mix > 0 || patch.fx.drive > 0;
    if (fxOn) { add('VCA.OUT', 'FX.IN', 'AUDIO', 'normal', 1, 'audio'); add('FX.OUT', 'OUT.IN', 'AUDIO', 'normal', 1, 'audio'); }
    else add('VCA.OUT', 'OUT.IN', 'AUDIO', 'normal', 1, 'audio');
    for (const src of ['KBD', 'SEQ', 'S960', 'ARP']) {
      if (src !== 'KBD' && !ctl[src] && !(src === 'S960' && ctl.seqKind === '960')) continue;
      const trig = src === 'KBD' ? 'GATE' : 'TRIG', tt = src === 'KBD' ? 'GATE' : 'TRIGGER';
      for (let n = 1; n <= 3; n++) if (p.mix[n - 1] > 0) add(src === 'S960' ? 'S960.CV1' : `${src}.CV`, `VCO${n}.CV`, 'CV', 'ctl', 1, src === 'KBD' ? 'gate' : 'step');
      const gateTargets = p.envModel === 1 ? ['EGA.GATE', 'EGB.GATE'] : ['EG.GATE'];
      for (const target of gateTargets) add(`${src}.${trig}`, target, tt, 'ctl', 1, src === 'KBD' ? 'gate' : 'step');
    }
    if (p.lfoPitch > 0) for (let n = 1; n <= 3; n++) if (p.mix[n - 1] > 0) add('LFO.OUT', `VCO${n}.CV`, 'CV', 'depth', p.lfoPitch, 'lfo');
    if (p.lfoAmp > 0) add('LFO.OUT', 'VCA.CV', 'CV', 'depth', p.lfoAmp, 'lfo');
    for (const c of patch.cables) {
      if (!(c.amount !== 0)) continue;
      const live = c.from.startsWith('LFO') ? 'lfo' : c.from.startsWith('EG') ? 'env' : c.from.startsWith('S960') ? 'step' : 'audio';
      const displayFrom = p.envModel === 1 && c.from === 'EG.OUT' ? 'EGA.OUT' : c.from;
      add(displayFrom, c.to, c.type, 'patch', c.amount, live);
    }
    return out;
  }
  /* Modules participating in the current patch; HOME can request the complete cabinet inventory. */
  function modulesForView(patch, ctl, showAll) {
    return showAll ? MODULE_ORDER.slice() : activeModules(patch, ctl);
  }
  /* modules used by the patch + anything a live connection touches */
  function activeModules(patch, ctl) {
    const s = new Set(patch.modules);
    if ((ctl && ctl.seqKind === '960') || (ctl && ctl.S960)) s.add('S960');
    ['VCF', 'VCA', 'EG', 'MIX', 'OUT'].forEach(m => s.add(m));
    if (patch.params.envModel === 1) { s.add('EGA'); s.add('EGB'); }
    for (const c of connections(patch, ctl)) { s.add(c.from.split('.')[0]); s.add(c.to.split('.')[0]); }
    for (let n = 0; n < 3; n++) if (patch.params.mix[n] > 0) s.add('VCO' + (n + 1));
    if (patch.params.noiseMix > 0) s.add('NOISE');
    return MODULE_ORDER.filter(m => s.has(m));
  }

  /* ---------- validation (used by tools/build_patches.js and the tests) ---------- */
  function validate(patch) {
    const err = [];
    const e = (m) => err.push(`${patch.id || '?'}: ${m}`);
    if (patch.schema !== 1) e('schema must be 1');
    const nameLimit = patch.webplayerOnly === true ? 24 : 15;
    if (!patch.name || patch.name.length > nameLimit) e('name missing or longer than ' + nameLimit + ' chars (' + (patch.webplayerOnly === true ? 'WebPlayer' : 'LCD') + ')');
    if (!['HISTORICAL', 'RECONSTRUCTION', 'INSPIRED'].includes(patch.origin && patch.origin.status)) e('origin.status must be HISTORICAL|RECONSTRUCTION|INSPIRED');
    if (!patch.origin || !Array.isArray(patch.origin.stated) || !Array.isArray(patch.origin.reconstructed)) e('origin.stated / origin.reconstructed missing');
    if (patch.origin && patch.origin.status === 'HISTORICAL' && !(patch.origin.sources || []).some(s => s.url)) e('HISTORICAL needs a source with a URL');
    if (!patch.play) e('play description missing');
    for (const m of patch.modules) if (!MODULES[m]) e('unknown module ' + m);
    if (patch.cables.length > E.MAX_CABLES) e('too many cables');
    for (const c of patch.cables) {
      if (!(c.from in SRC_MAP)) e(`cable source ${c.from} is not patchable`);
      if (!(c.to in DST_MAP)) e(`cable destination ${c.to} is not patchable`);
      if (!(c.type in TYPE_MAP)) { e('cable type ' + c.type); continue; }
      if (!E.cableCompatible(SRC_MAP[c.from], DST_MAP[c.to], TYPE_MAP[c.type])) e(`cable ${c.from}>${c.to} is not legal as ${c.type}`);
      if (!(Math.abs(c.amount) <= 1)) e('cable amount out of range');
    }
    const clean = E.sanitizePatch(toEngine(patch));
    const raw = toEngine(patch);
    if (clean.cables.length !== raw.cables.length) e('engine rejected a cable');
    for (const k of ['cutoff', 'res', 'attack', 'decay', 'sustain', 'release', 'glide', 'noiseMix', 'lfoHz', 'lfoPitch', 'lfoAmp', 'vcaGain', 'master'])
      if (Math.abs(clean[k] - raw[k]) > 1e-9) e(`param ${k}=${raw[k]} is clamped by the engine to ${clean[k]}`);
    for (let n = 0; n < 3; n++) for (const k of ['pw', 'fine', 'mix', 'fmIndex']) if (Math.abs(clean[k][n] - raw[k][n]) > 1e-9) e(`param ${k}[${n}] clamped`);
    for (const k of patch.macros) if (!P[k]) e('macro ' + k + ' unknown');
    if (patch.macros.length !== 4) e('need exactly 4 macros');
    const sq = patch.seq;
    if (!sq.patterns || sq.patterns.length !== 16 || !(sq.pat >= 0 && sq.pat < 16)) e('seq needs 16 patterns and pat 0..15');
    else for (const pt of sq.patterns) { if (pt.steps.length !== 16 || pt.len < 1 || pt.len > 16) e('pattern needs 16 steps and len 1..16'); for (const s of pt.steps) if (!(s.n >= 24 && s.n <= 96)) e('seq note out of range'); }
    const q = patch.s960;
    if (!q || !['FM1', 'pattern', '960'].includes(sq.kind)) e('seq.kind must be FM1|960 and s960 must exist');
    else {
      if (q.rows.length !== 3 || q.rows.some(r => r.length !== 8)) e('s960.rows must be 3x8');
      if (q.ranges.length !== 3 || q.ranges.some(r => ![2, 4, 8].includes(r))) e('s960.ranges must be 2|4|8');
      q.rows.forEach((r, i) => r.forEach(v => { if (!(v >= 0 && v <= q.ranges[i])) e('s960 value outside row range'); }));
      if (q.stage.length !== 8 || q.stage.some(x => ![0, 1, 2, 3].includes(x))) e('s960.stage must be 8 x 0|1|2|3');
      if (![1, 2, 3].includes(q.chain) || !(q.clock >= 0.1 && q.clock <= 20) || !(q.gate >= 0.1 && q.gate <= 1) || !(q.root >= 24 && q.root <= 72)) e('s960 clock/gate/root/chain out of range');
    }
    const ids = new Set(activeModules(patch, { SEQ: true, ARP: true }));
    for (const c of connections(patch, { SEQ: true, ARP: true })) for (const end of [c.from, c.to]) if (!MODULES[end.split('.')[0]]) e('connection to unknown module ' + end);
    return err;
  }

  const PRESET_BANK = Object.freeze({
    schema: 3,
    factoryCount: 35,
    initIndex: 35,
    userSlotCount: 8,
    totalCount: 44,
    migrateIndex(index, schema = 1) {
      if (!Number.isInteger(index) || index < 0) return 0;
      /* v1: 14 factory + INIT 14 + USER 1..4 at 15..18.
       * v2: 32 factory + INIT 32 + USER 1..8 at 33..40.
       * v3: 35 factory + INIT 35 + USER 1..8 at 36..43. */
      let migrated = index;
      if (schema < 2 && migrated >= 14) migrated += 18;
      if (schema < 3 && migrated >= 32) migrated += 3;
      return migrated;
    }
  });

  return { PRESET_BANK, MODULES, MODULE_ORDER, SRC_MAP, DST_MAP, TYPE_MAP, TYPE_NAME, PARAMS: P, PAGES, RATES, ARP_MODES,
           cableParam, cableGet, cableSet, cableRemove, cableTypeFor, sourceEndpoints, destinationEndpoints, addCable, removePatchCable,
           toNorm, fromNorm, format, pagesFor, toEngine, connections, activeModules, modulesForView, validate, noteName };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = M55MODEL;
