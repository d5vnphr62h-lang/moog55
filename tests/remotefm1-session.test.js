'use strict';
const assert=require('node:assert/strict');const S=require('../web/remote-fm1-session.js');
const raw=[0,1,127,128,255,42,99,201,3,4,5];assert.deepEqual(S.unpack7(S.pack7(raw)),raw);
const frame=S.encode(S.CMD.SESSION,[1,184,11,1,2,3,4]);assert.deepEqual(S.decode(frame),{ok:true,command:S.CMD.SESSION,body:[1,184,11,1,2,3,4]});assert.equal(S.decode([240,0,247]).ok,false);
const hello=Array(67).fill(0);hello[16]=2;hello[51]=240;hello[53]=240;hello[55]=0;hello[56]=132;const parsed=S.parseHelloR(hello);assert.equal(parsed.ok,true);assert.equal(parsed.protocol,2);assert.equal(parsed.screenWidth,240);
const s=S.create({hostId:0x12345678});s.hello=parsed;const sent=[];S.startSession(s,x=>sent.push(S.decode(x)),100);assert.equal(s.state,'starting');assert.equal(sent[0].command,S.CMD.SESSION);assert.equal(sent[0].body.length,7);
S.receive(s,{command:S.CMD.ACK,body:[]},x=>sent.push(S.decode(x)),120);assert.equal(s.state,'active');assert.equal(sent.at(-1).command,S.CMD.PANEL_REQ);
const panel=Array(29).fill(0);panel[24]=1;panel[25]=120;panel[26]=86;panel[27]=52;panel[28]=18;const ev=S.receive(s,{command:S.CMD.PANEL_R,body:panel},()=>{},200);assert.equal(ev[0].type,'panel-snapshot');assert.equal(S.tick(s,x=>sent.push(S.decode(x)),800).length,0);assert.equal(sent.at(-1).command,S.CMD.PANEL_REQ);assert.equal(S.tick(s,()=>{},1900)[0].reason,'panel-heartbeat-timeout');
console.log('RemoteFM1 session primitives: OK');

const noPanel= S.create(); noPanel.hello=parsed;
const noPanelSent=[]; S.startSession(noPanel,x=>noPanelSent.push(S.decode(x)),10);
S.receive(noPanel,{command:S.CMD.ACK,body:[]},x=>noPanelSent.push(S.decode(x)),20);
assert.equal(S.tick(noPanel,()=>{},1621)[0].reason,'panel-heartbeat-timeout');
