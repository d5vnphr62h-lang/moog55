'use strict';
const assert=require('assert');const S=require('../web/remote-fm1-panel-sync.js');
function body(){const b=Array(25).fill(0);b[0]=1;b[4]=2;const vals=[-2,0,10,0,0,0,32767];vals.forEach((v,i)=>{const n=v&65535;b[6+i*2]=n&255;b[7+i*2]=n>>8;});b[20]=255;b[21]=3;b[22]=88;b[23]=2;b[24]=7;return b;}
const p=S.parsePanelR(body(),0);assert.strictEqual(p.ok,true);assert.strictEqual(p.keys,1);assert.deepStrictEqual(p.enc,[-2,0,10,0,0,0,32767]);assert.strictEqual(p.master,1023);
assert.strictEqual(S.parsePanelR(body().concat([120,86,52,18]),0x8000).owner,0x12345678);
const state=S.createState(60);let ev=S.reconcile(state,p,100);assert.deepStrictEqual(ev.map(x=>x.type),['key','button','master']);assert.strictEqual(state.enc[0],-2);
const p2={...p,enc:[3,0,10,0,0,0,-32768],master:1022,keys:0,buttons:0};ev=S.reconcile(state,p2,200);assert.deepStrictEqual(ev.map(x=>x.type),['key','button','encoder','encoder','master']);assert.strictEqual(ev[2].delta,5);assert.strictEqual(ev[3].delta,1);
S.applyMidiEvent(state,{type:'key',key:0,on:true},250);S.applyMidiEvent(state,{type:'encoder',index:0,delta:1},250);S.applyMidiEvent(state,{type:'master',adc:900},250);
ev=S.reconcile(state,{...p2,keys:0,enc:[3,0,10,0,0,0,-32768],master:700},280);assert.strictEqual(ev.length,0);
ev=S.reconcile(state,{...p2,keys:0,enc:[3,0,10,0,0,0,-32768],master:700},311);assert.deepStrictEqual(ev.map(x=>x.type),['key','encoder','master']);
console.log('PANEL_R parser/reconciliation tests passed');
