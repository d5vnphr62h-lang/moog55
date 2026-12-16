'use strict';
const assert=require('assert');
const S=require('../web/remote-fm1-panel-sync.js');
function body(){
 const b=Array(25).fill(0);
 b[0]=1; b[4]=2; // key0 and button1
 // encoder counters: -2, 0, 10, 0, 0, 0, 32767
 const vals=[-2,0,10,0,0,0,32767];
 vals.forEach((v,i)=>{const n=v&65535;b[6+i*2]=n&255;b[7+i*2]=n>>8;});
 b[20]=0xff;b[21]=3; // 1023
 b[22]=0x58;b[23]=0x02; // 600mV
 b[24]=7; // session, velocity, pressure
 return b;
}
const p=S.parsePanelR(body(),0);
assert.strictEqual(p.ok,true);assert.strictEqual(p.keys,1);assert.strictEqual(p.buttons,2);
assert.deepStrictEqual(p.enc,[-2,0,10,0,0,0,32767]);assert.strictEqual(p.master,1023);
assert.strictEqual(p.batteryMv,600);assert.strictEqual(p.session,true);assert.strictEqual(p.pressure,true);
const withOwner=body().concat([0x78,0x56,0x34,0x12]);
assert.strictEqual(S.parsePanelR(withOwner,0x8000).owner,0x12345678);
assert.strictEqual(S.parsePanelR(body(),0x8000).error,'length');
assert.strictEqual(S.parsePanelR(body().slice(0,24),0).error,'length');
const state=S.createState(60);
let ev=S.reconcile(state,p,100);
assert.deepStrictEqual(ev.map(x=>x.type),['key','button','master']);
assert.strictEqual(state.enc[0],-2); // first reply is baseline, not a detent
// A second reply reports encoder absolute counter changes.
const p2={...p,enc:[3,0,10,0,0,0,-32768],master:1022,keys:0,buttons:0};
ev=S.reconcile(state,p2,200);
assert.deepStrictEqual(ev.map(x=>x.type),['key','button','encoder','encoder','master']);
assert.strictEqual(ev[2].delta,5);assert.strictEqual(ev[3].delta,1);
// Recent MIDI key/encoder/master wins over a stale snapshot until settle_ms.
S.applyMidiEvent(state,{type:'key',key:0,on:true},250);
S.applyMidiEvent(state,{type:'encoder',index:0,delta:1},250);
S.applyMidiEvent(state,{type:'master',adc:900},250);
const stale={...p2,keys:0,enc:[3,0,10,0,0,0,-32768],master:700};
ev=S.reconcile(state,stale,280);
assert.strictEqual(ev.length,0);
ev=S.reconcile(state,stale,311);
assert.deepStrictEqual(ev.map(x=>x.type),['encoder','master']); // key still down in panel snapshot? p2 says key0 up, MIDI set it down; after settle should correct too
// Correct the expected key correction on the next settled snapshot.
assert.strictEqual(state.keys&1,0);
console.log('PANEL_R parser/reconciliation tests passed');
