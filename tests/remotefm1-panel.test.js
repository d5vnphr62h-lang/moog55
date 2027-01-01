'use strict';
const assert=require('assert');const P=require('../web/remote-fm1-panel.js');let passed=0;
function test(name,fn){fn();passed++;console.log('ok - '+name);}
test('27 keys ch16 Note On/Off',()=>{for(let n=53;n<=79;n++){assert.deepStrictEqual(P.decode([0x9f,n,100],{}),{type:'key',on:true,note:n,key:n-53,velocity:100});assert.deepStrictEqual(P.decode([0x8f,n,0],{}),{type:'key',on:false,note:n,key:n-53,velocity:0});}});
test('14 buttons ch15',()=>P.BUTTONS.forEach((name,i)=>{assert.deepStrictEqual(P.decode([0x9e,i,127],{}),{type:'button',on:true,index:i,name});assert.deepStrictEqual(P.decode([0x8e,i,0],{}),{type:'button',on:false,index:i,name});}));
test('seven encoders use offset delta',()=>{for(let cc=16;cc<=22;cc++){assert.strictEqual(P.decode([0xbe,cc,63],{}).delta,-1);assert.strictEqual(P.decode([0xbe,cc,65],{}).delta,1);assert.strictEqual(P.decode([0xbe,cc,64],{}).reason,'zero-encoder-delta');}});
test('MASTER CC7/39 pending MSB and 10-bit ADC',()=>{const s={};assert.strictEqual(P.decode([0xbe,39,127],s).reason,'master-lsb-without-msb');P.decode([0xbe,7,64],s);assert.strictEqual(P.decode([0xbe,39,0],s).adc,512);});
test('poly-aftertouch and packet validation',()=>{assert.deepStrictEqual(P.decode([0xaf,60,55],{}),{type:'poly-aftertouch',note:60,key:7,pressure:55});assert.strictEqual(P.decode([0x9f,60],{}).reason,'length');assert.strictEqual(P.decode([0x9f,60,200],{}).reason,'data-byte');});
console.log(passed+' protocol tests passed');
