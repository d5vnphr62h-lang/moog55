'use strict';
const assert=require('node:assert/strict');
const Session=require('../web/remote-fm1-session.js');
const Panel=require('../web/remote-fm1-panel.js');
const Sync=require('../web/remote-fm1-panel-sync.js');
const Runtime=require('../web/remote-fm1-runtime-adapter.js');
const Production=require('../web/remote-fm1-production.js');
(async()=>{
 let sysexArgs=[],ordinary=[],ui=[],ticks=[],intervalFn=null,cleared=[],now=100; const realNow=Date.now; Date.now=()=>now;
 const input={id:'in1',name:'FM-1',state:'connected',onmidimessage:null};
 const output={id:'out1',name:'FM-1 Out',state:'connected',send:b=>ticks.push(Array.from(b))};
 const prior=()=>{};input.onmidimessage=prior;
 const access={inputs:new Map([['in1',input]]),outputs:new Map([['out1',output]]),onstatechange:null};
 const nav={requestMIDIAccess:async args=>{sysexArgs.push(args);return access;}};
 const fm={state:{cfg:{inputId:'in1',outputId:'out1'},onEvent:e=>ui.push(e)},handle:(b)=>ordinary.push(Array.from(b))};
 const prod=Production.create({fm1link:fm,runtime:Runtime,navigator:nav,
  setInterval:fn=>{intervalFn=fn;return 7;},clearInterval:id=>cleared.push(id)});
 const result=await prod.enable();
 assert.equal(result.ok,true);assert.deepEqual(sysexArgs,[{sysex:true}]);
 assert.notEqual(input.onmidimessage,prior,'adapter must own selected handler');
 input.onmidimessage({data:[0x90,60,90]});
 assert.equal(ordinary.length,1,'ordinary MIDI must be forwarded exactly once');
 // Complete HELLO/ACK handshake then press a panel key.
 const hello=Array(67).fill(0);hello[16]=2;hello[51]=240;hello[53]=240;
 input.onmidimessage({data:Session.encode(Session.CMD.HELLO_R,hello)});
 input.onmidimessage({data:Session.encode(Session.CMD.ACK,[])});
 input.onmidimessage({data:[0x9f,60,90]});
 assert.equal(prod.heldCount,1);
 // Heartbeat timeout must synthesize Note Off and detach the input.
 now=2000; intervalFn();
 assert.equal(prod.heldCount,0);
 assert.ok(ui.some(e=>e.type==='key'&&e.note===60&&e.on===false),'held note released on session loss');
 assert.equal(input.onmidimessage,prior,'previous handler restored after stop');
 assert.equal(prod.status,'idle');
 // Permission denial must leave normal FM1LINK path untouched.
 const denied=Production.create({fm1link:fm,runtime:Runtime,navigator:{requestMIDIAccess:async()=>{const e=new Error('denied');e.name='NotAllowedError';throw e;}},
  setInterval:()=>1,clearInterval:()=>{}});
 const deniedResult=await denied.enable();
 assert.equal(deniedResult.reason,'sysex-denied');
 // Explicit user disconnect also releases held notes.
 const second=await prod.enable(); assert.equal(second.ok,true);
 input.onmidimessage({data:Session.encode(Session.CMD.HELLO_R,hello)});
 input.onmidimessage({data:Session.encode(Session.CMD.ACK,[])});
 input.onmidimessage({data:[0x9f,61,88]}); assert.equal(prod.heldCount,1);
 prod.disable(); assert.equal(prod.heldCount,0);
 assert.ok(ui.some(e=>e.type==='key'&&e.note===61&&e.on===false),'held note released on user disconnect');
 // A disconnect listener must be installed even when MIDIAccess.onstatechange starts null.
 const third=await prod.enable(); assert.equal(third.ok,true);
 assert.equal(typeof access.onstatechange,'function');
 input.state='disconnected'; access.onstatechange(); input.state='connected';
 assert.equal(prod.status,'idle');
 assert.equal(input.onmidimessage,prior,'previous handler restored after device disconnect');
 // Output-port disconnect must stop the session, release held keys and restore the prior input handler.
 input.state='connected'; output.state='connected';
 const fourth=await prod.enable(); assert.equal(fourth.ok,true);
 input.onmidimessage({data:Session.encode(Session.CMD.HELLO_R,hello)});
 input.onmidimessage({data:Session.encode(Session.CMD.ACK,[])});
 input.onmidimessage({data:[0x9f,62,77]}); assert.equal(prod.heldCount,1);
 output.state='disconnected'; access.onstatechange();
 assert.equal(prod.status,'idle');
 assert.equal(prod.heldCount,0);
 assert.equal(input.onmidimessage,prior,'previous handler restored after output disconnect');
 assert.ok(ui.some(e=>e.type==='key'&&e.note===62&&e.on===false),'held note released on output disconnect');
 output.state='connected';
 // RemoteFM1 is bidirectional: do not start a session without an output port.
 const noOutInput={id:'in-no-out',name:'FM-1 Input',state:'connected',onmidimessage:null};
 const noOutAccess={inputs:new Map([['in-no-out',noOutInput]]),outputs:new Map(),onstatechange:null};
 const noOut=Production.create({fm1link:fm,runtime:Runtime,
  navigator:{requestMIDIAccess:async()=>noOutAccess},setInterval:()=>1,clearInterval:()=>{}});
 const noOutResult=await noOut.enable();
 assert.equal(noOutResult.ok,false);
 assert.equal(noOutResult.reason,'select-unambiguous-output');
 assert.equal(noOutInput.onmidimessage,null,'no session starts without an output port');
 // No answer from the device: stop instead of claiming to be active forever.
 const quiet=await prod.enable(); assert.equal(quiet.ok,true);
 assert.equal(fm.state.claimedInputId,'in1');
 now+=4000; intervalFn();
 assert.equal(prod.status,'idle');
 assert.equal(fm.state.claimedInputId,null);
 // Separate port objects per MIDIAccess (as in browsers): FM1LINK must ignore the claimed device.
 const FM1=require('../web/fm1link.js');
 const port=()=>({id:'dev',name:'FM-1',state:'connected',onmidimessage:null,send(){}});
 const basic=port(), sx=port(), seen=[];
 const basicNav={requestMIDIAccess:async()=>({inputs:new Map([['dev',basic]]),outputs:new Map(),onstatechange:null})};
 Object.defineProperty(globalThis,'navigator',{value:basicNav,configurable:true});
 FM1.state.onEvent=e=>seen.push(e.type); Object.assign(FM1.state.cfg,{inputId:'dev',outputId:'',inputChosen:true});
 assert.equal((await FM1.connect()).ok,true);
 const dual=Production.create({fm1link:FM1,runtime:Runtime,setInterval:()=>1,clearInterval:()=>{},
  navigator:{requestMIDIAccess:async()=>({inputs:new Map([['dev',sx]]),outputs:new Map([['dev',port()]]),onstatechange:null})}});
 assert.equal((await dual.enable()).ok,true);
 const note={data:[0x9f,60,90]};
 basic.onmidimessage(note); sx.onmidimessage(note);
 assert.deepEqual(seen,['key'],'one physical key must give one event');
 dual.disable(); seen.length=0; basic.onmidimessage(note);
 assert.deepEqual(seen,['note'],'FM1LINK resumes after RemoteFM1 stops');
 Date.now=realNow;
 console.log('RemoteFM1 production opt-in tests passed');
})().catch(e=>{console.error(e);process.exitCode=1;});
