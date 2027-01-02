const assert = require('assert');
const fs = require('fs');
const path = require('path');
const dir = path.join(__dirname, '..', 'shared', 'patches', 'factory');
const read = file => JSON.parse(fs.readFileSync(path.join(dir, file), 'utf8'));
const expected = [
  {file:'32-disco-circuit.json', id:'factory-32', bpm:126, rate:'1/16', len:16,
   notes:[41,41,44,41,48,44,41,39,41,41,44,41,48,44,41,39],
   gates:[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0]},
  {file:'33-chariots-fire.json', id:'factory-33', bpm:120, rate:'1/8', len:16,
   notes:[64,59,64,68,66,64,59,64,69,68,66,64,59,61,64,66],
   gates:Array(16).fill(1)},
  {file:'21-rainglass-gtr.json', id:'factory-21', bpm:91, rate:'1/8', len:16,
   notes:[54,61,58,54,52,59,63,59,54,61,58,54,52,59,63,59],
   gates:[1,0,1,1,0,0,1,0,1,0,1,1,0,0,1,0]}
];
for (const e of expected) {
  const p = read(e.file);
  assert.strictEqual(p.id,e.id);
  assert.strictEqual(p.seq.bpm,e.bpm);
  assert.strictEqual(p.seq.rate,e.rate);
  assert.strictEqual(p.seq.pat,0);
  assert.strictEqual(p.seq.patterns[0].len,e.len);
  assert.deepStrictEqual(p.seq.patterns[0].steps.map(s=>s.n),e.notes,e.file+' note contour');
  assert.deepStrictEqual(p.seq.patterns[0].steps.map(s=>s.g),e.gates,e.file+' gate contour');
  assert.strictEqual(p.seq.patterns.length,16);
  assert(p.seq.patterns[0].steps.every(s=>Number.isInteger(s.n)&&s.n>=0&&s.n<=127&&s.g>=0&&s.g<=1&&s.a>=0&&s.a<=1));
}
console.log('3 song-inspired factory patterns: tempo, rate, notes, gates and 16-pattern bank OK');
