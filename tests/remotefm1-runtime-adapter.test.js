'use strict';
const assert=require('node:assert/strict');
const Session=require('../web/remote-fm1-session.js');
const Panel=require('../web/remote-fm1-panel.js');
const Sync=require('../web/remote-fm1-panel-sync.js');
const Runtime=require('../web/remote-fm1-runtime-adapter.js');
let t=100, emitted=[],ordinary=[],states=[],sent=[];
const input={onmidimessage:null},output={send:b=>sent.push(Array.from(b))};
const a=Runtime.createAdapter({session:Session,panel:Panel,panelSync:Sync,
  emit:e=>emitted.push(e),onOrdinary:(b,d)=>ordinary.push({b,d}),
  onState:s=>states.push(s),now:()=>t});
assert.equal(a.connect(input,output),true);
assert.equal(a.enabled,true);
assert.deepEqual(sent[0],Session.helloRequest());
assert.equal(typeof input.onmidimessage,'function');
const hello=Array(67).fill(0);hello[16]=2;hello[25]=0;hello[51]=240;hello[53]=240;hello[55]=0x80;
input.onmidimessage({data:Session.encode(Session.CMD.HELLO_R,hello)});
assert.equal(a.state,'starting');
assert.equal(Session.decode(sent[1]).command,Session.CMD.SESSION);
input.onmidimessage({data:Session.encode(Session.CMD.ACK,[])});
assert.equal(a.state,'active');
assert.equal(Session.decode(sent[2]).command,Session.CMD.PANEL_REQ);
// Raw key/button/encoder are normalized to the legacy UI event shape.
input.onmidimessage({data:[0x9f,60,91]});
input.onmidimessage({data:[0x9e,2,127]});
input.onmidimessage({data:[0xbe,16,65]});
assert.deepEqual(emitted.slice(-3),[
 {type:'key',on:true,note:60,vel:91,k:7,key:7},
 {type:'btn',name:'FX',on:true},
 {type:'enc',e:0,name:'select',delta:1,mode:'rel64'}
]);
// Invalid/unrelated MIDI is delegated, never double-emitted.
input.onmidimessage({data:[0x90,60,100]});
assert.equal(ordinary.length,1);
// PANEL_R snapshot reconciles and suppresses a duplicate key event inside settle window.
const body=Array(25).fill(0);body[0]=1<<7;body[24]=1;
t=120;input.onmidimessage({data:Session.encode(Session.CMD.PANEL_R,body)});
assert.equal(emitted.filter(e=>e.type==='key'&&e.note===60).length,1);
// Session keepalive and heartbeat timeout are deterministic via tick().
t=700;a.tick(t);assert.equal(Session.decode(sent.at(-1)).command,Session.CMD.PANEL_REQ);
t=1801;const timeout=a.tick(t);assert.equal(timeout[0].reason,'panel-heartbeat-timeout');
assert.equal(a.state,'lost');
// Disconnect detaches handler and does not send an end-session for a lost session.
a.disconnect();assert.equal(input.onmidimessage,null);assert.equal(a.enabled,false);
// SysEx permission is requested only through explicit RemoteFM1 access helper.
let accessArgs=null;const fakeNav={requestMIDIAccess:async args=>(accessArgs=args,{ok:true})};
a.requestAccess(fakeNav).then(()=>{assert.deepEqual(accessArgs,{sysex:true});console.log('RemoteFM1 runtime adapter tests passed');}).catch(e=>{throw e;});
