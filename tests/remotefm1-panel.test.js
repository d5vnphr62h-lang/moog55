'use strict';
const assert=require('assert');
const P=require('../web/remote-fm1-panel.js');
let passed=0;
function test(name,fn){fn();passed++;console.log('ok - '+name);}
test('all 27 FM-1 keys: ch16, F3..G5, Note On and Note Off',()=>{
  for(let n=53;n<=79;n++){
    const on=P.decode([0x9f,n,100],{});
    assert.deepStrictEqual(on,{type:'key',on:true,note:n,key:n-53,velocity:100});
    const off=P.decode([0x8f,n,0],{});
    assert.deepStrictEqual(off,{type:'key',on:false,note:n,key:n-53,velocity:0});
    const zero=P.decode([0x9f,n,0],{});
    assert.strictEqual(zero.on,false);
  }
  assert.strictEqual(P.decode([0x9f,52,100],{}).type,'ignored');
  assert.strictEqual(P.decode([0x9f,80,100],{}).type,'ignored');
  assert.strictEqual(P.decode([0x9e,60,100],{}).type,'ignored');
});
test('all 14 panel buttons: channel15 note index, press and release',()=>{
  P.BUTTONS.forEach((name,i)=>{
    assert.deepStrictEqual(P.decode([0x9e,i,127],{}),{type:'button',on:true,index:i,name});
    assert.deepStrictEqual(P.decode([0x8e,i,0],{}),{type:'button',on:false,index:i,name});
  });
  assert.strictEqual(P.decode([0x9e,14,127],{}).type,'ignored');
  assert.strictEqual(P.decode([0x9f,12,127],{}).type,'ignored');
});
test('seven panel encoders use offset delta value-64, not two-complement',()=>{
  for(let cc=16;cc<=22;cc++){
    assert.strictEqual(P.decode([0xbe,cc,1],{}).delta,-63);
    assert.strictEqual(P.decode([0xbe,cc,63],{}).delta,-1);
    assert.strictEqual(P.decode([0xbe,cc,65],{}).delta,1);
    assert.strictEqual(P.decode([0xbe,cc,127],{}).delta,63);
    assert.strictEqual(P.decode([0xbe,cc,64],{}).reason,'zero-encoder-delta');
    assert.strictEqual(P.decode([0xbf,cc,65],{}).type,'ignored','CC on ch16 must not be accepted');
  }
  assert.strictEqual(P.decode([0xbe,23,65],{}).type,'ignored');
});
test('MASTER CC7/39: LSB requires pending MSB; recover 10-bit ADC',()=>{
  const state={};
  assert.strictEqual(P.decode([0xbe,39,127],state).reason,'master-lsb-without-msb');
  assert.strictEqual(P.decode([0xbe,7,64],state).type,'master-pending');
  const result=P.decode([0xbe,39,0],state);
  assert.strictEqual(result.v14,8192);
  assert.strictEqual(result.adc,512);
  assert.strictEqual(result.value,512/1023);
  assert.strictEqual(state.masterMsb,null);
  P.decode([0xbe,7,127],state);
  P.decode([0xbe,7,0],state); // a new MSB supersedes the pending half
  const next=P.decode([0xbe,39,0],state);
  assert.strictEqual(next.adc,0);
});
test('MASTER state is isolated per FM-1/engine instance',()=>{
  const a={},b={};
  P.decode([0xbe,7,127],a);
  assert.strictEqual(P.decode([0xbe,39,0],b).reason,'master-lsb-without-msb');
  assert.strictEqual(P.decode([0xbe,39,0],a).adc,1016);
});
test('poly-aftertouch and strict MIDI packet validation',()=>{
  assert.deepStrictEqual(P.decode([0xaf,60,55],{}),{type:'poly-aftertouch',note:60,key:7,pressure:55});
  assert.strictEqual(P.decode([0x9f,60],{}).reason,'length');
  assert.strictEqual(P.decode([0x9f,60,200],{}).reason,'data-byte');
  assert.strictEqual(P.decode([0xf0,1,2],{}).type,'ignored');
  assert.strictEqual(P.decode([0x9f,60,1,2],{}).reason,'length');
  assert.strictEqual(P.decode([0x9f,60,1.5],{}).reason,'byte');
});
console.log(passed+' protocol tests passed');
