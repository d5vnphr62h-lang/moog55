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
console.log('7 song patterns and 35-slot factory-bank structure OK');
