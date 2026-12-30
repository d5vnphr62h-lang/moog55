'use strict';
const assert = require('assert');
const { Transport } = require('../web/transport.js');

const cases = [
  ['01-lucky-man.json', 'LUCKY MAN', 120, [[62,1,.90],[62,0,0],[66,1,.80],[66,0,0],[69,1,.85],[69,0,0],[71,1,.80],[71,0,0],[74,1,.95],[74,0,0],[73,1,.75],[71,1,.75],[69,1,.90],[69,0,0],[62,1,.85],[62,0,0]]],
  ['04-pop-corn.json', 'POP CORN', 138, [[74,1,.90],[74,0,0],[72,1,.80],[72,0,0],[74,1,.85],[74,0,0],[69,1,.80],[69,0,0],[65,1,.85],[65,0,0],[69,1,.75],[69,0,0],[62,1,.95],[62,0,0],[62,0,0],[62,0,0]]],
  ['11-karn-evil-9.json', 'KARN EVIL 9 SEQ', 136, [[40,1,.95],[52,1,.75],[43,1,.80],[45,1,.85],[40,1,.90],[50,1,.75],[48,1,.80],[47,1,.85],[40,1,.95],[52,1,.75],[43,1,.80],[45,1,.85],[47,1,.90],[45,1,.75],[43,1,.80],[42,1,.70]]],
  ['12-tangerine-schulze.json', 'TD SCHULZE SEQ', 118, [[48,1,.90],[55,1,.65],[51,1,.75],[60,1,.70],[48,1,.85],[55,1,.65],[58,1,.80],[55,1,.65],[48,1,.90],[55,1,.65],[51,1,.75],[60,1,.70],[50,1,.85],[53,1,.70],[55,1,.80],[46,1,.65]]],
  ['02-tomita-choir.json', 'TOMITA CHOIR', 72, [[60,1,.85],[60,0,0],[60,0,0],[60,0,0],[60,0,0],[60,0,0],[60,0,0],[60,0,0],[64,1,.80],[64,0,0],[64,0,0],[64,0,0],[64,0,0],[64,0,0],[64,0,0],[64,0,0]]],
  ['03-frankenstein.json', 'FRANKEN SWOOSH', 124, [[45,1,1],[45,0,0],[45,0,0],[45,0,0],[57,1,.85],[57,0,0],[57,0,0],[57,0,0],[48,1,.90],[48,0,0],[43,1,.80],[43,0,0],[45,1,.95],[45,0,0],[45,0,0],[45,0,0]]]
];

for (const [file, name, bpm, expected] of cases) {
  const patch = require('../patches/' + file);
  assert.strictEqual(patch.name, name);
  assert.strictEqual(patch.seq.kind, 'FM1', name + ' must use the 16-step pattern sequencer');
  assert(patch.modules.includes('SEQ'), name + ' must expose the sequencer module');
  assert.strictEqual(patch.seq.bpm, bpm);
  assert.strictEqual(patch.seq.rate, '1/16');
  assert.strictEqual(patch.seq.pat, 0);
  assert.strictEqual(patch.seq.patterns[0].len, 16);
  assert.deepStrictEqual(patch.seq.patterns[0].steps.map(s => [s.n, s.g, s.a]), expected);
  console.log('ok -', name, '16-step song pattern');
}

{
  const steps = [{n:60,g:1,a:0},{n:62,g:1,a:.5},{n:64,g:1,a:1},...Array.from({length:13},()=>({n:60,g:0,a:0}))];
  const cfg = { seq:{bpm:120,rate:'1/16',gate:.5,swing:50,pat:0,patterns:[{len:3,steps}]}, arp:{} };
  const events=[]; let now=0;
  const tr=new Transport({now:()=>now,noteOn:(n,v,w)=>events.push({n,v,w}),noteOff:()=>{},getHeld:()=>[],getCfg:()=>cfg,onStep:()=>{},rand:()=>0});
  tr.start('SEQ');
  while(now<.5){now+=.025;tr.tick();}
  assert.deepStrictEqual(events.slice(0,3).map(e=>e.v),[90,109,127]);
  console.log('ok - fractional accent maps continuously to MIDI velocity');
}
console.log('6 song patterns + accent transport tests passed');
