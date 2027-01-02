const assert = require('assert');
const fs = require('fs');
const path = require('path');

const dir = path.join(__dirname, '..', 'shared', 'patches', 'factory');
const files = fs.readdirSync(dir).filter(f => f.endsWith('.json')).sort();
const patches = files.map(file => JSON.parse(fs.readFileSync(path.join(dir, file), 'utf8')));
const byId = new Map(patches.map(p => [p.id, p]));

assert.strictEqual(patches.length, 35, 'factory bank must contain 35 records');
assert.strictEqual(new Set(patches.map(p => p.id)).size, 35, 'factory ids must be unique');
assert.strictEqual(new Set(patches.map(p => p.index)).size, 35, 'factory indices must be unique');
assert.deepStrictEqual(patches.map(p => p.index).sort((a,b)=>a-b),
  [...Array.from({length:12},(_,i)=>i+1), ...Array.from({length:23},(_,i)=>i+14)],
  'factory indices must be 1-12 and 14-36; index 13 remains the separate RAM-only INIT slot');

const cases = [
  {id:'jarre-alien-drone', bpm:104, notes:[52,52,55,55,59,59,57,57,52,52,55,55,59,59,62,62], gates:[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0], accents:[.8,0,.65,0,.75,0,.65,0,.8,0,.65,0,.75,0,.7,0]},
  {id:'jarre-mono-glide', bpm:118, notes:[67,67,69,69,71,71,74,74,72,72,71,71,69,69,67,67], gates:[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0], accents:[.9,0,.75,0,.85,0,.8,0,.9,0,.7,0,.8,0,.75,0]},
  {id:'m55-disco-pulse-var', bpm:130, notes:[41,41,41,53,41,41,41,53,36,36,48,36,38,38,50,38], gates:Array(16).fill(1), accents:[.9,.6,.75,.7,.85,.6,.75,.7,.9,.6,.75,.65,.85,.6,.8,.65]},
  {id:'jarre-engine-g', bpm:111, notes:[43,43,43,46,46,48,43,43,43,43,41,41,43,46,46,43], gates:[1,0,1,1,0,1,1,0,1,0,1,0,1,1,0,1], accents:[.95,0,.7,.85,0,.8,.75,0,.9,0,.8,0,.85,.75,0,.7]},
  {id:'shine-on-you-crazy-diamond', bpm:68, notes:[55,55,55,55,55,55,55,55,62,55,55,55,55,55,55,55], gates:[1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0], accents:[.85,0,0,0,0,0,0,0,.8,0,0,0,0,0,0,0]},
  {id:'autobahn', bpm:160, notes:[48,48,48,48,55,55,52,52,48,48,48,48,50,50,43,43], gates:[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0], accents:[.85,0,.7,0,.8,0,.75,0,.85,0,.7,0,.8,0,.75,0]},
  {id:'cars', bpm:129, notes:[62,62,62,62,64,64,67,67,69,69,67,67,64,64,62,62], gates:[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0], accents:[.9,0,.75,0,.85,0,.9,0,.95,0,.8,0,.85,0,.8,0]}
];
for (const c of cases) {
  const p = byId.get(c.id);
  assert(p, c.id + ' missing from factory bank');
  assert.strictEqual(p.seq.bpm, c.bpm, c.id + ' BPM');
  assert.strictEqual(p.seq.pat, 0, c.id + ' active pattern');
  assert.strictEqual(p.seq.patterns.length, 16, c.id + ' 16-pattern bank');
  const first = p.seq.patterns[0];
  assert.strictEqual(first.len, 16, c.id + ' active pattern length');
  assert.deepStrictEqual(first.steps.map(s=>s.n), c.notes, c.id + ' notes');
  assert.deepStrictEqual(first.steps.map(s=>s.g), c.gates, c.id + ' gates');
  assert.deepStrictEqual(first.steps.map(s=>s.a), c.accents, c.id + ' accents');
  assert(first.steps.every(s=>Number.isInteger(s.n)&&s.n>=0&&s.n<=127&&s.g>=0&&s.g<=1&&s.a>=0&&s.a<=1), c.id + ' step bounds');
}
assert.strictEqual(byId.get('shine-on-you-crazy-diamond').index,34);
assert.strictEqual(byId.get('autobahn').index,35);
assert.strictEqual(byId.get('cars').index,36);
assert.strictEqual(byId.get('shine-on-you-crazy-diamond').params.fine[1],8.5);
assert.strictEqual(byId.get('autobahn').params.fine[1],3.5);
assert.strictEqual(byId.get('cars').params.fine[1],6.5);
assert.strictEqual(byId.get('shine-on-you-crazy-diamond').cables[0].amount,.4);
assert.strictEqual(byId.get('autobahn').cables[0].amount,.58);
assert.strictEqual(byId.get('cars').cables[0].amount,.42);

const shine = byId.get('shine-on-you-crazy-diamond');
assert.deepStrictEqual(shine.params.wave, [2,1,0]);
assert.strictEqual(shine.params.fine[1], 8.5);
assert.strictEqual(shine.params.cutoff, 1450);
assert.strictEqual(shine.params.res, 0.22);
assert.strictEqual(shine.params.attack, 0.18);
assert.strictEqual(shine.params.decay, 0.65);
assert.strictEqual(shine.params.sustain, 0.85);
assert.strictEqual(shine.params.release, 0.9);
assert.strictEqual(shine.fx.rev.mix, 0.65);
assert.strictEqual(shine.cables[0].amount, 0.40);
assert(shine.origin.reconstructed.some(s => s.includes('Chorus mix 0.42') && s.includes('not emulated')));
assert(shine.origin.reconstructed.some(s => s.includes('FilterSwell .50, Chorus .42, Release .85, Reverb .65')));

const autobahn = byId.get('autobahn');
assert.deepStrictEqual(autobahn.params.wave, [2,3,0]);
assert.strictEqual(autobahn.params.pw[1], 0.5);
assert.strictEqual(autobahn.params.fine[1], 3.5);
assert.strictEqual(autobahn.params.cutoff, 1650);
assert.strictEqual(autobahn.params.res, 0.34);
assert.strictEqual(autobahn.params.attack, 0.003);
assert.strictEqual(autobahn.params.decay, 0.17);
assert.strictEqual(autobahn.params.sustain, 0.30);
assert.strictEqual(autobahn.params.release, 0.095);
assert.strictEqual(autobahn.fx.drive, 0.22);
assert.strictEqual(autobahn.fx.dly.time, 0.188);
assert.strictEqual(autobahn.fx.dly.mix, 0.28);
assert.strictEqual(autobahn.fx.dly.fb, 0.25);
assert.strictEqual(autobahn.fx.rev.mix, 0.20);
assert.strictEqual(autobahn.macros[3], 'fx.dly.time');

const cars = byId.get('cars');
assert.deepStrictEqual(cars.params.wave, [2,3,0]);
assert.strictEqual(cars.params.pw[1], 0.45);
assert.strictEqual(cars.params.fine[1], 6.5);
assert.strictEqual(cars.params.cutoff, 2400);
assert.strictEqual(cars.params.res, 0.25);
assert.strictEqual(cars.params.attack, 0.004);
assert.strictEqual(cars.params.decay, 0.22);
assert.strictEqual(cars.params.sustain, 0.60);
assert.strictEqual(cars.params.release, 0.14);
assert.strictEqual(cars.fx.rev.mix, 0.24);
assert.strictEqual(cars.macros[2], 'vcf.res');
assert(cars.origin.reconstructed.some(s => s.includes('VCF resonance as a clearly limited placeholder')));
assert.strictEqual(cars.cables[0].amount, 0.42);
assert(cars.origin.reconstructed.some(s => s.includes('Chorus mix 0.30') && s.includes('not emulated')));
assert(cars.origin.reconstructed.some(s => s.includes('Brightness .68, Detune .40, Chorus .30, Release .30')));

console.log('7 song patterns, 35-slot bank and new-patch parameter mappings OK');
