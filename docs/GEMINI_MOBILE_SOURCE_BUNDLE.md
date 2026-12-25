# M55 Pocket — Gemini mobile source bundle

Snapshot of `d5vnphr62h-lang/moog55`, branch `test/remotefm1-midi-worklet`.

Purpose: attach this single Markdown file to Gemini on a phone for source-based review. This is a static snapshot, not a live GitHub connection. Confirm the current branch HEAD before acting on findings. Do not invent line numbers or assume comments prove upstream protocol behavior.

Branch HEAD when assembled: `7864a20f1611e3f3a36146450399ee98bf7f189b` (verify current HEAD).

## Included source files

- `web/remote-fm1-panel.js` — blob SHA `ef77bb11e62a3d861c49d04a0f9cdcd2a2ea8e93`
- `web/remote-fm1-panel-sync.js` — blob SHA `87a13a7df99db9d05b860e51b27bf2aa300bcfec`
- `web/remote-fm1-session.js` — blob SHA `2060770b1a4db0fde561f5ede5369b1ac5a824e7`
- `web/m55-worklet.js` — blob SHA `eefe764eddcf3f20d6b6d575fd93fac36a09763c`
- `web/fm1link.js` — blob SHA `9b55e29cd2a8b31607970e6a520c04a8f0e6e36c`
- `web/test/remotefm1-midi-worklet.html` — blob SHA `6a6dc5768976c2ad796209a41fa257cdd668bfce`
- `tests/remotefm1-panel.test.js` — blob SHA `e98b09db2234a20442c8303712b7132cc6b2fa69`
- `tests/remotefm1-panel-sync.test.js` — blob SHA `27e87218a48bc9b498fd2827c9fb5452174b2e3e`
- `tests/remotefm1-session.test.js` — blob SHA `77bc3cdc0b997037aa17a17050b36ef29722b790`
- `.github/workflows/remotefm1-tests.yml` — blob SHA `057c76c7d4d33b4e35abb2da2d449d71749140bc`
- `LICENSE` — blob SHA `14e2f777f6c395e7e04ab4aa306bbcc4b0c1120e`

---

## FILE: `web/remote-fm1-panel.js`

Blob SHA: `ef77bb11e62a3d861c49d04a0f9cdcd2a2ea8e93`

````text
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 M55 Pocket contributors
 * Independently authored RemoteFM1 panel-protocol adapter.
 */
(function(root){
  'use strict';
  const KEY_CH=16, PANEL_CH=15, KEY_FIRST=53, KEY_LAST=79;
  const BUTTONS=['OCT-','OCT+','FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC'];
  function decode(bytes,state){
    state=state||{};
    const d=Array.from(bytes||[]);
    if(!d.length||d.some(x=>!Number.isInteger(x)||x<0||x>255)) return {type:'invalid',reason:'byte'};
    const status=d[0], command=status&0xf0, channel=(status&15)+1;
    if(status<0x80||status>=0xf0) return {type:'ignored',reason:'status'};
    const length=(command===0xc0||command===0xd0)?2:3;
    if(d.length!==length) return {type:'invalid',reason:'length'};
    for(let i=1;i<d.length;i++) if(d[i]>127) return {type:'invalid',reason:'data-byte'};
    const a=d[1], b=d[2]||0;
    if((command===0x90||command===0x80)&&channel===KEY_CH&&a>=KEY_FIRST&&a<=KEY_LAST){
      const on=command===0x90&&b>0;
      return {type:'key',on,note:a,key:a-KEY_FIRST,velocity:on?b:0};
    }
    if(command===0xa0&&channel===KEY_CH&&a>=KEY_FIRST&&a<=KEY_LAST)
      return {type:'poly-aftertouch',note:a,key:a-KEY_FIRST,pressure:b};
    if((command===0x90||command===0x80)&&channel===PANEL_CH&&a<BUTTONS.length){
      const on=command===0x90&&b>0;
      return {type:'button',on,index:a,name:BUTTONS[a]};
    }
    if(command===0xb0&&channel===PANEL_CH){
      if(a>=16&&a<=22){
        const delta=b-64;
        return delta===0?{type:'ignored',reason:'zero-encoder-delta'}:
          {type:'encoder',index:a-16,cc:a,delta};
      }
      if(a===7){state.masterMsb=b;return {type:'master-pending',msb:b};}
      if(a===39){
        if(!Number.isInteger(state.masterMsb)) return {type:'ignored',reason:'master-lsb-without-msb'};
        const v14=(state.masterMsb<<7)|b;
        state.masterMsb=null;
        const adc=v14>>4;
        return {type:'master',v14,adc,value:adc/1023};
      }
    }
    return {type:'ignored',reason:'not-panel-message'};
  }
  root.RemoteFM1Panel={decode,BUTTONS:BUTTONS.slice(),KEY_FIRST,KEY_LAST,KEY_CH,PANEL_CH};
  if(typeof module!=='undefined'&&module.exports) module.exports=root.RemoteFM1Panel;
})(typeof globalThis!=='undefined'?globalThis:this);

````

---

## FILE: `web/remote-fm1-panel-sync.js`

Blob SHA: `87a13a7df99db9d05b860e51b27bf2aa300bcfec`

````text
/* M55 Pocket — RemoteFM1 PANEL_R state reconciliation.
 * Protocol fields are implemented from RemoteFM1 protocol v2 (proto/rfm1.h,
 * docs/PROTOCOL.md §2 and host/include/rfm/panel.h). This is an independent adapter.
 * SPDX-License-Identifier: MPL-2.0
 */
(function(root){
 'use strict';
 const NKEYS=27, NBTNS=14, NENC=7, LEN=25, LEN_OWNER=29;
 const F_SESSION=1, F_VEL=2, F_PRESS=4;
 const u16=(b,o)=>b[o]|(b[o+1]<<8);
 const u32=(b,o)=>(b[o]|(b[o+1]<<8)|(b[o+2]<<16)|(b[o+3]<<24))>>>0;
 const i16=(b,o)=>{const v=u16(b,o);return v&0x8000?v-0x10000:v;};
 function parsePanelR(body,caps){
   const b=Array.from(body||[]), hasOwner=!!(caps&0x8000);
   const expected=hasOwner?LEN_OWNER:LEN;
   if(b.length!==expected) return {ok:false,error:'length',expected,actual:b.length};
   if(b.some(x=>!Number.isInteger(x)||x<0||x>255)) return {ok:false,error:'byte'};
   const enc=[]; for(let i=0;i<NENC;i++) enc.push(i16(b,6+i*2));
   return {ok:true,keys:u32(b,0)&0x07ffffff,buttons:u16(b,4)&0x3fff,enc,
     master:Math.min(1023,u16(b,20)),batteryMv:u16(b,22),flags:b[24],
     owner:hasOwner?u32(b,25):null,
     session:!!(b[24]&F_SESSION),velocity:!!(b[24]&F_VEL),pressure:!!(b[24]&F_PRESS)};
 }
 function createState(settleMs){
   return {settleMs:Number.isFinite(settleMs)?Math.max(0,settleMs):60,
     keys:0,buttons:0,enc:Array(NENC).fill(0),master:0,batteryMv:0,
     havePanel:false,haveMaster:false,lastKey:Array(NKEYS).fill(0),
     lastButton:Array(NBTNS).fill(0),lastEncoder:Array(NENC).fill(0),lastMaster:0};
 }
 function settled(last,now,windowMs){return !last || (now-last)>=windowMs;}
 function reconcile(s,r,now){
   if(!r||!r.ok) return [];
   const events=[], first=!s.havePanel;
   s.batteryMv=r.batteryMv;
   for(let k=0;k<NKEYS;k++){
     const want=(r.keys>>>k)&1, have=(s.keys>>>k)&1;
     if(want!==have&&settled(s.lastKey[k],now,s.settleMs)){
       if(want)s.keys|=(1<<k);else s.keys&=~(1<<k);
       events.push({type:'key',key:k,note:53+k,on:!!want,velocity:(r.velocity?null:100),source:'resync'});
     }
   }
   for(let k=0;k<NBTNS;k++){
     const want=(r.buttons>>>k)&1,have=(s.buttons>>>k)&1;
     if(want!==have&&settled(s.lastButton[k],now,s.settleMs)){
       if(want)s.buttons|=(1<<k);else s.buttons&=~(1<<k);
       events.push({type:'button',index:k,on:!!want,source:'resync'});
     }
   }
   for(let k=0;k<NENC;k++){
     // First PANEL_R establishes absolute encoder-counter baseline; it is not movement.
     if(first)s.enc[k]=r.enc[k];
     else {
       const delta=((r.enc[k]-s.enc[k]+32768)&0xffff)-32768;
       if(delta&&settled(s.lastEncoder[k],now,s.settleMs)){
         s.enc[k]=r.enc[k]; events.push({type:'encoder',index:k,delta,source:'resync'});
       }
     }
   }
   if(r.master!==s.master&&settled(s.lastMaster,now,s.settleMs)){
     s.master=r.master;events.push({type:'master',adc:r.master,value:r.master/1023,source:'resync'});
   }
   s.haveMaster=true;s.havePanel=true;
   return events;
 }
 function applyMidiEvent(s,event,now){
   if(!event||event.type==='ignored'||event.type==='invalid'||event.type==='master-pending')return;
   if(event.type==='key'){
     const mask=1<<event.key;
     if(event.on)s.keys|=mask;else s.keys&=~mask;
     s.lastKey[event.key]=now||1;
   } else if(event.type==='button'){
     const mask=1<<event.index;
     if(event.on)s.buttons|=mask;else s.buttons&=~mask;
     s.lastButton[event.index]=now||1;
   } else if(event.type==='encoder'){
     s.enc[event.index]=(s.enc[event.index]+event.delta)&0xffff;
     s.lastEncoder[event.index]=now||1;
   } else if(event.type==='master'){
     s.master=event.adc;s.haveMaster=true;s.lastMaster=now||1;
   }
 }
 root.RemoteFM1PanelSync={parsePanelR,createState,reconcile,applyMidiEvent,
   constants:{LEN,LEN_OWNER,NKEYS,NBTNS,NENC,F_SESSION,F_VEL,F_PRESS}};
 if(typeof module!=='undefined'&&module.exports) module.exports=root.RemoteFM1PanelSync;
})(typeof globalThis!=='undefined'?globalThis:this);

````

---

## FILE: `web/remote-fm1-session.js`

Blob SHA: `2060770b1a4db0fde561f5ede5369b1ac5a824e7`

````text
/* M55 Pocket — RemoteFM1 protocol-v2 session primitives.
 * Independently authored adapter; protocol facts follow RemoteFM1 proto/rfm1.h
 * and docs/PROTOCOL.md. SPDX-License-Identifier: MPL-2.0
 */
(function(root){
 'use strict';
 const CMD={HELLO:0x01,SESSION:0x10,LEDS:0x11,TILES:0x12,PANEL_REQ:0x13,TOUCH:0x14,HELLO_R:0x41,ACK:0x46,FRAME_ACK:0x52,PANEL_R:0x53};
 const CAP={HOST_ID:0x8000,TOUCH:0x0400};
 function bytes(a){return Array.from(a||[]);}
 function pack7(input){
   const src=bytes(input), out=[];
   for(let i=0;i<src.length;i+=7){
     let hi=0; const chunk=src.slice(i,i+7);
     for(let j=0;j<chunk.length;j++){if(!Number.isInteger(chunk[j])||chunk[j]<0||chunk[j]>255)throw new Error('invalid byte');if(chunk[j]&128)hi|=1<<j;}
     out.push(hi,...chunk.map(v=>v&127));
   }
   return out;
 }
 function unpack7(input){
   const src=bytes(input),out=[];let i=0;
   while(i<src.length){const hi=src[i++];if(hi>127)throw new Error('invalid 7-bit header');const n=Math.min(7,src.length-i);if(n<=0)throw new Error('truncated 7-bit block');for(let j=0;j<n;j++){const v=src[i++];if(v>127)throw new Error('invalid packed byte');out.push(v|(((hi>>j)&1)<<7));}}
   return out;
 }
 function encode(cmd,body=[]){if(!Number.isInteger(cmd)||cmd<0||cmd>127)throw new Error('invalid command');return [0xF0,0x7D,0x52,0x46,cmd,...pack7(body),0xF7];}
 function decode(frame){
   const f=bytes(frame);if(f.length<6||f[0]!==0xF0||f[1]!==0x7D||f[2]!==0x52||f[3]!==0x46||f[f.length-1]!==0xF7)return {ok:false,error:'frame'};
   try{return {ok:true,command:f[4],body:unpack7(f.slice(5,-1))};}catch(e){return {ok:false,error:e.message};}
 }
 function parseHelloR(body){
   const b=bytes(body);if(b.length!==67)return {ok:false,error:'length',actual:b.length};
   const u16=o=>b[o]|(b[o+1]<<8);
   const sxq=u16(29),transports=b[25];
   return {ok:true,protocol:b[16],firmware:String.fromCharCode(...b.slice(17,25)).replace(/\0.*$/,''),transports,sxq16:sxq,bluetooth:sxq<=256&&!!(transports&0x10),screenWidth:u16(51),screenHeight:u16(53),caps:u16(55),maxFrames:b[57],session:!!b[58],hostId:!!(u16(55)&CAP.HOST_ID),touch:!!(u16(55)&CAP.TOUCH)};
 }
 function create(opts={}){
   const hostId=(opts.hostId>>>0)||0x4D353501, keepalive=opts.keepaliveMs||3000;
   return {state:'idle',hello:null,hostId,keepalive,lastPanelAt:0,lastSendAt:0,requestedTouch:0,owner:null};
 }
 function helloRequest(){return encode(CMD.HELLO,Array.from('M55 Pocket').map(c=>c.charCodeAt(0)));}
 function startSession(s,send,now){
   if(!s.hello||!s.hello.ok)throw new Error('HELLO_R required');
   const body=[1,s.keepalive&255,(s.keepalive>>8)&255];
   if(s.hello.hostId)body.push(s.hostId&255,(s.hostId>>>8)&255,(s.hostId>>>16)&255,(s.hostId>>>24)&255);
   send(encode(CMD.SESSION,body));s.state='starting';s.lastSendAt=now||1;s.lastPanelAt=0;
 }
 function receive(s,message,send,now){
   if(!message||!Number.isInteger(message.command))return [];
   if(message.command===CMD.HELLO_R){
     s.hello=parseHelloR(message.body);if(!s.hello.ok){s.state='error';return [];}
     s.state=s.hello.session?'session-observed':'discovered';return [];
   }
   if(message.command===CMD.ACK&&s.state==='starting'){
     s.state='active';s.lastSendAt=now||1;send(encode(CMD.PANEL_REQ,[]));
     if(s.hello.touch&&s.requestedTouch)send(encode(CMD.TOUCH,[s.requestedTouch]));
     return [{type:'session-active'}];
   }
   if(message.command===CMD.PANEL_R){
     const b=bytes(message.body);if(b.length!==25&&b.length!==29)return [{type:'protocol-error',reason:'PANEL_R length'}];
     const flags=b[24],owner=b.length===29?(b[25]|(b[26]<<8)|(b[27]<<16)|(b[28]<<24))>>>0:null;
     s.lastPanelAt=now||1;s.owner=owner;
     if(!(flags&1)){s.state='lost';return [{type:'session-lost',reason:'panel-session-flag-clear'}];}
     if(owner!==null&&owner!==0&&owner!==s.hostId){s.state='taken';return [{type:'session-taken',owner}];}
     if(s.state==='active'||s.state==='starting')return [{type:'panel-snapshot',body:b}];
     return [];
   }
   return [];
 }
 function tick(s,send,now){
   if(s.state!=='active')return [];
   if(s.lastPanelAt&&now-s.lastPanelAt>1600){s.state='lost';return [{type:'session-lost',reason:'panel-heartbeat-timeout'}];}
   if(now-(s.lastSendAt||0)>=500){send(encode(CMD.PANEL_REQ,[]));s.lastSendAt=now;}
   return [];
 }
 function endSession(s,send){
   if(s.state==='active'||s.state==='starting'){
     const b=[0,s.keepalive&255,(s.keepalive>>8)&255];
     if(s.hello&&s.hello.hostId)b.push(s.hostId&255,(s.hostId>>>8)&255,(s.hostId>>>16)&255,(s.hostId>>>24)&255);
     send(encode(CMD.SESSION,b));
   }
   s.state='idle';s.lastPanelAt=0;s.lastSendAt=0;s.hello=null;
 }
 root.RemoteFM1Session={CMD,CAP,pack7,unpack7,encode,decode,parseHelloR,create,helloRequest,startSession,receive,tick,endSession};
 if(typeof module!=='undefined'&&module.exports)module.exports=root.RemoteFM1Session;
})(typeof globalThis!=='undefined'?globalThis:this);

````

---

## FILE: `web/m55-worklet.js`

Blob SHA: `eefe764eddcf3f20d6b6d575fd93fac36a09763c`

````text
/* M55 DSP – AudioWorklet engine v0.5 (JS port of dsp-c/m55_dsp.c, v0.3.1 semantics)
 *
 * Deviations from the C reference (all deliberate, all listed in review/FINDINGS.md):
 *   D1 ladder filter: cutoff is capped so the per-step coefficient g <= G_MAX (explicit
 *      integrator is not stable above that; C version saturates at fs = 22.05 kHz).
 *   D2 voice stealing: prefers voices already in RELEASE (oldest first) before held notes.
 *   D3 retrigger / steal: envelope restarts from its CURRENT level (no click to 0).
 *   D4 poly<->mono switch and 'panic' release all voices (no stuck gates).
 * Additions in v0.5 (not in C): lfoWave/lfoPitch(PMD)/lfoAmp(AMD) patch fields, pitch bend, timed events (message.f = target frame),
 *   EXT1/EXT2 external CV sources (960 rows 2/3),
 *   glide (portamento), mix[3] (per-VCO level), noiseMix (noise into the mixer). Defaults reproduce the C output exactly.
 * The same file runs in an AudioWorkletGlobalScope and in Node (module.exports) for tests.
 */
'use strict';

const M55 = (() => {
  const MAX_VOICES = 8, MAX_CABLES = 12;
  const LIN_FM_MAX_HZ = 240, VCF_MOD_OCTAVES = 4;
  const G_MAX = 0.7;
  const WAVE = { SINE: 0, TRIANGLE: 1, SAW: 2, RECT: 3, COUNT: 4 };
  const NOISE = { WHITE: 0, PINK: 1, COUNT: 2 };
  const ENV = { IDLE: 0, ATTACK: 1, DECAY: 2, SUSTAIN: 3, RELEASE: 4 };
  const SRC = { VCO1: 0, VCO2: 1, VCO3: 2, LFO: 3, EG1: 4, NOISE: 5, VCF: 6, TRIG1: 7, EXT1: 8, EXT2: 9, COUNT: 10 };
  const DST = { VCO1_1V: 0, VCO1_FM: 1, VCO2_1V: 2, VCO2_FM: 3, VCO3_1V: 4, VCF_CUT: 5, VCA: 6, LFO_RATE: 7, COUNT: 8 };
  const SIG = { AUDIO: 0, CV: 1, GATE: 2, TRIGGER: 3, COUNT: 4 };
  const TWO_PI = 2 * Math.PI;

  const isf = Number.isFinite;
  const clampF = (x, lo, hi, fb) => (!isf(x) ? fb : x < lo ? lo : x > hi ? hi : x);
  const wrap = (x) => { if (!isf(x)) return 0; x = x - Math.floor(x); return x >= 1 ? 0 : x; };

  function polyBlep(t, dt) {
    if (!(dt > 1e-6) || !isf(dt)) return 0;
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
  }
  /* D6 (JS only, this.cal): 4-sample band-limiting (cubic B-spline kernel) instead of the 2-sample polyBLEP; BLAMP for the triangle.
     Residual for a unit step is r(x); returned value is 2*r (step height 2), same convention as polyBlep(). */
  let HQ = true;
  function blep4(t, dt) {
    if (!(dt > 1e-6) || dt > 0.24) return polyBlep(t, dt);
    let x, r;
    if (t < 2 * dt) { x = t / dt; r = x < 1 ? -(0.5 - 2 * x / 3 + x * x * x / 3 - x * x * x * x / 8) : -Math.pow(2 - x, 4) / 24; }
    else if (t > 1 - 2 * dt) { x = (t - 1) / dt; r = x > -1 ? 0.5 + 2 * x / 3 - x * x * x / 3 - x * x * x * x / 8 : Math.pow(x + 2, 4) / 24; }
    else return 0;
    return 2 * r;
  }
  function blamp4(t, dt) {                   /* residual of a unit-slope kink, in samples; even in x */
    let x;
    if (t < 2 * dt) x = t / dt; else if (t > 1 - 2 * dt) x = (1 - t) / dt; else return 0;
    if (x < 1) return 7 / 30 - x / 2 + x * x / 3 - x * x * x * x / 12 + x * x * x * x * x / 40;
    return 4 / 15 - 2 * x / 3 + 2 * x * x / 3 - x * x * x / 3 + x * x * x * x / 12 - x * x * x * x * x / 120;
  }
  function oscillator(phase, dt, wave, pulseWidth) {
    const p = wrap(phase);
    const d = clampF(dt, 0, 0.49, 0);
    const pw = clampF(pulseWidth, 0.05, 0.95, 0.5);
    switch (wave) {
      case WAVE.SINE: return Math.sin(TWO_PI * p);
      case WAVE.TRIANGLE: {
        let y = 1 - 4 * Math.abs(p - 0.5);
        if (HQ && d > 1e-6 && d <= 0.24) y += 8 * d * (blamp4(p, d) - blamp4(wrap(p + 0.5), d));
        return y;
      }
      case WAVE.SAW: return clampF(2 * p - 1 - (HQ ? blep4(p, d) : polyBlep(p, d)), -1.25, 1.25, 0);
      case WAVE.RECT: {
        const B = HQ ? blep4 : polyBlep;
        let y = p < pw ? 1 : -1;
        y += B(p, d);
        y -= B(wrap(p + 1 - pw), d);
        return clampF(y, -1.25, 1.25, 0);
      }
      default: return 0;
    }
  }

  function lfoShape(ph, w) {
    switch (w) { case 1: return 1 - 4 * Math.abs(ph - 0.5); case 2: return 2 * ph - 1; case 3: return ph < 0.5 ? 1 : -1; default: return Math.sin(TWO_PI * ph); }
  }

  function cableCompatible(src, dst, type) {
    if (!(src >= 0 && src < SRC.COUNT) || !(dst >= 0 && dst < DST.COUNT) || !(type >= 0 && type < SIG.COUNT)) return false;
    switch (type) {
      case SIG.AUDIO:
        return (src === SRC.VCO1 || src === SRC.VCO2 || src === SRC.VCO3 || src === SRC.NOISE || src === SRC.VCF) &&
               (dst === DST.VCO1_FM || dst === DST.VCO2_FM || dst === DST.VCF_CUT || dst === DST.VCA);
      case SIG.CV:
        if (dst === DST.LFO_RATE) return src === SRC.LFO || src === SRC.EG1 || src === SRC.VCF || src === SRC.TRIG1 || src === SRC.EXT1 || src === SRC.EXT2 ||
                                         src === SRC.VCO1 || src === SRC.VCO2 || src === SRC.VCO3;
        return (src === SRC.LFO || src === SRC.EG1 || src === SRC.VCO1 || src === SRC.VCO2 || src === SRC.VCO3 || src === SRC.VCF || src === SRC.EXT1 || src === SRC.EXT2) &&
               (dst === DST.VCO1_1V || dst === DST.VCO2_1V || dst === DST.VCO3_1V || dst === DST.VCF_CUT || dst === DST.VCA);
      case SIG.GATE:
      case SIG.TRIGGER:
        return (src === SRC.LFO || src === SRC.EG1 || src === SRC.TRIG1) &&
               (dst === DST.VCF_CUT || dst === DST.VCA || dst === DST.LFO_RATE);
      default: return false;
    }
  }
  /* UI helper: first signal type that makes (src,dst) legal, or -1. */
  function cableType(src, dst) {
    for (const t of [SIG.CV, SIG.AUDIO, SIG.GATE]) if (cableCompatible(src, dst, t)) return t;
    return -1;
  }

  function defaultPatch() {
    return sanitizePatch({
      name: 'M55_INIT', poly: true, octave: 0, master: 0.75,
      wave: [WAVE.SAW, WAVE.TRIANGLE, WAVE.SINE], baseHz: [440, 440, 440], fine: [0, 0, 0], pw: [0.5, 0.5, 0.5], fmIndex: [0.25, 0.25, 0.25],
      lfoHz: 4, noise: NOISE.WHITE, attack: 0.01, decay: 0.2, sustain: 0.7, release: 0.25,
      cutoff: 1800, res: 0.25, vcaExp: true, vcaGain: 0.8,
      lfoWave: 0, lfoPitch: 0, lfoAmp: 0,
      cables: [{ src: SRC.EG1, dst: DST.VCF_CUT, type: SIG.CV, amount: 0.45, enabled: true }],
    });
  }
  function sanitizePatch(s) {
    const p = {};
    p.name = String(s.name || 'PATCH').slice(0, 15);
    p.poly = !!s.poly;
    p.octave = Math.round(clampF(+s.octave, -4, 4, 0));
    p.master = clampF(+s.master, 0, 1, 0);
    p.lfoHz = clampF(+s.lfoHz, 0.05, 40, 4);
    p.noise = (s.noise === 0 || s.noise === 1) ? s.noise : NOISE.WHITE;
    p.attack = clampF(+s.attack, 0.0005, 10, 0.01);
    p.decay = clampF(+s.decay, 0.001, 10, 0.2);
    p.sustain = clampF(+s.sustain, 0, 1, 0);
    p.release = clampF(+s.release, 0.001, 10, 0.25);
    p.cutoff = clampF(+s.cutoff, 20, 18000, 1000);
    p.res = clampF(+s.res, 0, 0.96, 0);
    p.vcaExp = !!s.vcaExp;
    p.vcaGain = clampF(+s.vcaGain, 0, 1, 0);
    p.lfoWave = Math.round(clampF(+s.lfoWave, 0, 3, 0));   /* 0 sine 1 tri 2 saw 3 square */
    p.lfoPitch = clampF(+s.lfoPitch, 0, 1, 0);              /* PMD: 1.0 = +-0.5 octave */
    p.lfoAmp = clampF(+s.lfoAmp, 0, 1, 0);                  /* AMD: 1.0 = full tremolo */
    p.glide = clampF(+s.glide, 0, 2, 0);                    /* portamento time in s (0 = off) */
    p.noiseMix = clampF(+s.noiseMix, 0, 2, 0);              /* noise level into the mixer */
    p.mix = [];
    p.wave = []; p.baseHz = []; p.fine = []; p.pw = []; p.fmIndex = [];
    for (let i = 0; i < 3; i++) {
      const w = s.wave && s.wave[i];
      p.wave[i] = (w >= 0 && w < WAVE.COUNT && Number.isInteger(w)) ? w : WAVE.SAW;
      p.baseHz[i] = clampF(s.baseHz && +s.baseHz[i], 1, 10000, 440);
      p.fine[i] = clampF(s.fine && +s.fine[i], -100, 100, 0);
      p.pw[i] = clampF(s.pw && +s.pw[i], 0.05, 0.95, 0.5);
      p.fmIndex[i] = clampF(s.fmIndex && +s.fmIndex[i], 0, 1, 0);
      p.mix[i] = clampF(s.mix && s.mix[i] !== undefined ? +s.mix[i] : 1, 0, 1, 1);
    }
    p.cables = [];
    for (const c of (s.cables || []).slice(0, MAX_CABLES)) {
      if (!c || !c.enabled || !cableCompatible(c.src, c.dst, c.type)) continue;
      p.cables.push({ src: c.src, dst: c.dst, type: c.type, amount: clampF(+c.amount, -1, 1, 0), enabled: true });
    }
    return p;
  }
  
  function noteToFreq(note, octave, cents, cvOct, baseHz) {
    const base = (isf(baseHz) && baseHz > 1 && baseHz < 10000) ? baseHz : 440;
    const semis = (note - 69) + clampF(octave, -4, 4, 0) * 12 + clampF(cents, -100, 100, 0);
    const hz = base * Math.pow(2, semis / 12 + clampF(cvOct, -8, 8, 0));
    return clampF(hz, 0.01, 20000, 440);
  }

  function newVoice() {
    return { phase: [0, 0, 0], prevOsc: [0, 0, 0], envLevel: 0, relStart: 0, stage: ENV.IDLE, note: 0, vel: 0, gate: false,
             trigRem: 0, pressure: 0, age: 0, pitch: 0, pitchSet: false, s: [0, 0, 0, 0], fbPrev: 0, inPrev: 0, outPrev: 0 };
  }

  class Engine {
    constructor(sampleRate) {
      this.fs = (isf(sampleRate) && sampleRate > 1000 && sampleRate <= 192000) ? sampleRate : 48000;
      this.patch = defaultPatch();
      this.voices = Array.from({ length: MAX_VOICES }, newVoice);
      this.clock = 0; this.lfoPhase = 0; this.lfoPrev = 0;
      this.cal = true; this.kMax = 4.5; this.rng = 0x55921A04; this.pink = new Array(7).fill(0);
      this.lastPoly = this.patch.poly; this.bend = 0; this.ext = [0, 0];
    }
    setExt(i, v) { if (i === 0 || i === 1) this.ext[i] = clampF(+v, -1, 1, 0); }   /* external CV inputs (sequencer rows 2/3) */
    setBend(semitones) { this.bend = clampF(+semitones, -24, 24, 0); }
    setPatch(raw) {
      const np = sanitizePatch(raw);
      if (np.poly !== this.lastPoly) this.panic(); /* D4 */
      this.lastPoly = np.poly;
      this.patch = np;
    }
    panic() {
      for (const v of this.voices) { v.gate = false; v.pressure = 0; if (v.stage !== ENV.IDLE && v.stage !== ENV.RELEASE) { v.relStart = clampF(v.envLevel, 0, 1, 0); v.stage = ENV.RELEASE; } }
    }
    noteOn(note, velocity) {
      const p = this.patch;
      if (!(note >= 0 && note <= 127) || !(velocity >= 1 && velocity <= 127)) return;
      let idx = 0;
      if (p.poly) {
        idx = -1;
        for (let i = 0; i < MAX_VOICES; i++) if (!this.voices[i].gate && this.voices[i].stage === ENV.IDLE) { idx = i; break; }
        if (idx < 0) { /* D2: oldest releasing voice first, else oldest held */
          let best = -1;
          for (let i = 0; i < MAX_VOICES; i++) {
            const v = this.voices[i]; if (v.gate) continue;
            if (best < 0 || ageOlder(v.age, this.voices[best].age)) best = i;
          }
          if (best < 0) { best = 0; for (let i = 1; i < MAX_VOICES; i++) if (ageOlder(this.voices[i].age, this.voices[best].age)) best = i; }
          idx = best;
        }
      }
      const v = this.voices[idx];
      if (v.stage === ENV.IDLE) { v.s = [0, 0, 0, 0]; v.fbPrev = v.inPrev = v.outPrev = 0; v.phase = [0, 0, 0]; v.prevOsc = [0, 0, 0]; v.envLevel = 0; }
      /* D3: do not reset envLevel when stealing/retriggering */
      /* glide (portamento): mono glides from the last pitch, poly only when a voice is stolen */
      if (!(p.glide > 0) || !v.pitchSet || (p.poly && v.stage === ENV.IDLE)) v.pitch = note;
      v.pitchSet = true;
      v.note = note; v.vel = velocity / 127; v.pressure = 0; v.gate = true; v.stage = ENV.ATTACK; v.relStart = 0;
      v.trigRem = Math.max(1, Math.floor(0.001 * this.fs + 0.5));
      v.age = (++this.clock) >>> 0;
    }
    setPressure(note, pressure) { for (const v of this.voices) if (v.gate && v.note === note) v.pressure = clampF(+pressure, 0, 1, 0); }
    noteOff(note) {
      const count = this.patch.poly ? MAX_VOICES : 1;
      for (let i = 0; i < count; i++) {
        const v = this.voices[i];
        if (v.gate && v.note === note) {
          v.gate = false; v.pressure = 0;
          if (v.stage !== ENV.IDLE && v.stage !== ENV.RELEASE) { v.relStart = clampF(v.envLevel, 0, 1, 0); v.stage = ENV.RELEASE; }
        }
      }
    }
    envStep(v, dt) {
      const p = this.patch, step = dt;
      if (!v.gate && v.stage !== ENV.IDLE && v.stage !== ENV.RELEASE) { v.relStart = clampF(v.envLevel, 0, 1, 0); v.stage = ENV.RELEASE; }
      switch (v.stage) {
        case ENV.ATTACK: v.envLevel += step / p.attack; if (v.envLevel >= 1) { v.envLevel = 1; v.stage = ENV.DECAY; } break;
        case ENV.DECAY: v.envLevel -= (1 - p.sustain) * step / p.decay; if (v.envLevel <= p.sustain) { v.envLevel = p.sustain; v.stage = ENV.SUSTAIN; } break;
        case ENV.SUSTAIN: v.envLevel = p.sustain; break;
        case ENV.RELEASE:
          v.envLevel -= v.relStart * step / p.release;
          if (v.envLevel <= 0.0001 || !isf(v.envLevel)) { v.envLevel = 0; v.relStart = 0; v.stage = ENV.IDLE; }
          break;
        default: v.envLevel = 0;
      }
      return clampF(v.envLevel, 0, 1, 0);
    }
    ladder(v, input, cutoff, res) {
      const ir = this.fs * 2;
      /* D5 (JS only): this.cal=true makes the nominal cutoff the real -6 dB/pole corner: the C reference uses
         g=tan(pi*fc/ir) in a forward-Euler stage, which puts the real corner about 1 octave under the label. */
      const cal = this.cal !== false;
      const fcMax = cal ? Math.min(0.45 * ir, -Math.log(1 - G_MAX) * ir / (2 * Math.PI)) : Math.min(0.45 * ir, (ir / Math.PI) * Math.atan(G_MAX)); /* D1 */
      const fc = clampF(cutoff, 20, fcMax, 1000);
      const g = cal ? 1 - Math.exp(-2 * Math.PI * fc / ir) : Math.tan(Math.PI * fc / ir);
      const k = clampF(res * (cal ? this.kMax : 3.85), 0, 4.6, 0);
      const xs = [0.5 * (v.inPrev + input), input], ys = [0, 0], s = v.s;
      for (let j = 0; j < 2; j++) {
        const u = Math.tanh(clampF(xs[j] - k * v.fbPrev, -4, 4, 0));
        let a = s[0] + g * (u - Math.tanh(s[0]));
        s[0] = clampF(a, -2, 2, 0);
        for (let i = 1; i < 4; i++) { a = s[i] + g * (Math.tanh(s[i - 1]) - Math.tanh(s[i])); s[i] = clampF(a, -2, 2, 0); }
        v.fbPrev = s[3]; ys[j] = s[3];
      }
      v.inPrev = input; v.outPrev = 0.5 * (ys[0] + ys[1]);
      return v.outPrev;
    }
    noise() {
      let x = this.rng || 0x55921A04;
      x ^= x << 13; x ^= x >>> 17; x ^= x << 5; x >>>= 0; this.rng = x;
      const white = (x & 0x00ffffff) / 8388608 - 1;
      if (this.patch.noise === NOISE.WHITE) return white;
      const b = this.pink;
      b[0] = 0.99886 * b[0] + white * 0.0555179; b[1] = 0.99332 * b[1] + white * 0.0750759;
      b[2] = 0.96900 * b[2] + white * 0.1538520; b[3] = 0.86650 * b[3] + white * 0.3104856;
      b[4] = 0.55000 * b[4] + white * 0.5329522; b[5] = -0.7616 * b[5] - white * 0.0168980;
      const y = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + white * 0.5362) * 0.11;
      b[6] = white * 0.115926;
      return clampF(y, -1.25, 1.25, 0);
    }
    render(out, n, off = 0) {
      HQ = this.cal !== false;
      const p = this.patch, fs = this.fs, dt = 1 / fs, cables = p.cables;
      const vlimit = p.poly ? MAX_VOICES : 1;
      for (let f = 0; f < n; f++) {
        let lfoMod = 0;
        const v0 = this.voices[0];
        for (const c of cables) {
          if (c.dst !== DST.LFO_RATE) continue;
          let src = 0;
          switch (c.src) {
            case SRC.EG1: src = v0.envLevel; break;
            case SRC.LFO: src = this.lfoPrev; break;
            case SRC.VCF: src = v0.outPrev; break;
            case SRC.TRIG1: src = v0.trigRem ? 1 : 0; break;
            case SRC.EXT1: src = this.ext[0]; break; case SRC.EXT2: src = this.ext[1]; break;
            case SRC.VCO1: src = v0.prevOsc[0]; break;
            case SRC.VCO2: src = v0.prevOsc[1]; break;
            case SRC.VCO3: src = v0.prevOsc[2]; break;
          }
          lfoMod += clampF(src, -1.25, 1.25, 0) * clampF(c.amount, -1, 1, 0) * 4;
        }
        const lfoHz = clampF(p.lfoHz + lfoMod, 0.05, 40, 4);
        this.lfoPhase = wrap(this.lfoPhase + lfoHz * dt);
        const lfo = lfoShape(this.lfoPhase, p.lfoWave);
        this.lfoPrev = lfo;
        const noise = this.noise();
        let mix = 0, active = 0;
        for (let vi = 0; vi < vlimit; vi++) {
          const v = this.voices[vi];
          const env = this.envStep(v, dt);
          const trig = v.trigRem ? 1 : 0;
          if (v.trigRem) v.trigRem--;
          if (v.stage === ENV.IDLE && !v.gate) continue;
          active++;
          let cv0 = 0, cv1 = 0, cv2 = 0, fm0 = 0, fm1 = 0, cutMod = 0, gainMod = 0;
          for (const c of cables) {
            if (c.dst === DST.LFO_RATE) continue;
            let src;
            switch (c.src) {
              case SRC.VCO1: src = v.prevOsc[0]; break; case SRC.VCO2: src = v.prevOsc[1]; break; case SRC.VCO3: src = v.prevOsc[2]; break;
              case SRC.LFO: src = lfo; break; case SRC.EG1: src = env; break; case SRC.NOISE: src = noise; break;
              case SRC.VCF: src = v.outPrev; break; case SRC.TRIG1: src = trig; break;
              case SRC.EXT1: src = this.ext[0]; break; case SRC.EXT2: src = this.ext[1]; break; default: continue;
            }
            const val = src * c.amount;
            switch (c.dst) {
              case DST.VCO1_1V: cv0 += val; break; case DST.VCO2_1V: cv1 += val; break; case DST.VCO3_1V: cv2 += val; break;
              case DST.VCO1_FM: fm0 += val * p.fmIndex[0] * LIN_FM_MAX_HZ; break;
              case DST.VCO2_FM: fm1 += val * p.fmIndex[1] * LIN_FM_MAX_HZ; break;
              case DST.VCF_CUT: cutMod += val * VCF_MOD_OCTAVES; break;
              case DST.VCA: gainMod += val; break;
            }
          }
          if (p.glide > 0) v.pitch += (v.note - v.pitch) * (1 - Math.exp(-dt * 4 / p.glide)); else v.pitch = v.note;
          const pm = lfo * p.lfoPitch * 0.5;
          const cvs = [cv0 + pm, cv1 + pm, cv2 + pm], fms = [fm0, fm1, 0];
          let sum = 0;
          for (let o = 0; o < 3; o++) {
            let fr = noteToFreq(v.pitch + this.bend, p.octave, p.fine[o], cvs[o], p.baseHz[o]);
            fr = clampF(fr + fms[o], 0.01, 0.45 * fs, 440);
            const step = fr / fs;
            const smp = oscillator(v.phase[o], step, p.wave[o], p.pw[o]);
            v.prevOsc[o] = smp; v.phase[o] = wrap(v.phase[o] + step); sum += smp * p.mix[o];
          }
          sum = (sum + p.noiseMix * noise) / 3;
          const cutoff = clampF(p.cutoff * Math.pow(2, clampF(cutMod, -8, 8, 0)), 20, 18000, 1000);
          const filtered = this.ladder(v, sum, cutoff, p.res);
          let gain = clampF(p.vcaGain * env * v.vel * (1 + 0.5 * v.pressure) + gainMod, 0, 1.5, 0);
          if (p.vcaExp) gain *= gain;
          if (p.lfoAmp > 0) gain *= 1 - p.lfoAmp * 0.5 * (1 + lfo);
          mix += filtered * gain;
        }
        const norm = active ? mix / Math.sqrt(active) : 0;
        out[off + f] = clampF(norm * p.master, -1, 1, 0);
      }
    }
  }
  function ageOlder(a, b) { return a !== b && (((b - a) >>> 0) < 0x80000000); }

  return { Engine, defaultPatch, sanitizePatch, cableCompatible, cableType, noteToFreq, WAVE, NOISE, ENV, SRC, DST, SIG, MAX_VOICES, MAX_CABLES };
})();

if (typeof registerProcessor === 'function') {
  class M55Processor extends AudioWorkletProcessor {
    constructor() {
      super();
      this.engine = new M55.Engine(sampleRate);
      this.queue = [];                       /* events with a target frame {f, m}, kept sorted */
      this.scope = new Float32Array(256); this.scopePos = 0; this.sinceReport = 0;
      this.port.onmessage = (e) => {
        const m = e.data;
        if (typeof m.f === 'number') { this.queue.push({ f: m.f, m }); this.queue.sort((a, b) => a.f - b.f); }
        else this.apply(m);
      };
    }
    apply(m) {
      const en = this.engine;
      if (m.t === 'on') en.noteOn(m.note, m.vel);
      else if (m.t === 'off') en.noteOff(m.note);
      else if (m.t === 'patch') en.setPatch(m.patch);
      else if (m.t === 'bend') en.setBend(m.semis);
      else if (m.t === 'pressure') en.setPressure(m.note, m.value);
      else if (m.t === 'ext') en.setExt(m.i, m.v);
      else if (m.t === 'panic') { en.panic(); this.queue.length = 0; }
    }
    process(_in, outputs) {
      const out = outputs[0][0], n = out.length, q = this.queue;
      let pos = 0;
      while (pos < n) {                      /* split the block at every due event: sample-accurate timing */
        while (q.length && q[0].f <= currentFrame + pos) this.apply(q.shift().m);
        const next = q.length ? Math.min(n, Math.max(pos + 1, q[0].f - currentFrame)) : n;
        this.engine.render(out, next - pos, pos); pos = next;
      }
      for (let ch = 1; ch < outputs[0].length; ch++) outputs[0][ch].set(out);
      for (let i = 0; i < n; i += 2) { this.scope[this.scopePos] = out[i]; this.scopePos = (this.scopePos + 1) & 255; }
      this.sinceReport += n;
      if (this.sinceReport >= sampleRate / 30) {
        this.sinceReport = 0;
        const sc = new Float32Array(256);
        for (let i = 0; i < 256; i++) sc[i] = this.scope[(this.scopePos + i) & 255];
        const env = this.engine.voices.map(v => v.stage === M55.ENV.IDLE && !v.gate ? 0 : v.envLevel);
        this.port.postMessage({ t: 'meter', scope: sc, env, lfo: this.engine.lfoPrev }, [sc.buffer]);
      }
      return true;
    }
  }
  registerProcessor('m55-processor', M55Processor);
}
if (typeof module !== 'undefined' && module.exports) module.exports = M55;

````

---

## FILE: `web/fm1link.js`

Blob SHA: `104d573b54c3f426ea22d09228f1a0ab4a6f3050`

````text
/* SPDX-License-Identifier: MPL-2.0
 * M55 Pocket RemoteFM1 host bridge. Independently authored against RemoteFM1 protocol v2.
 * Handles SysEx session ownership, panel MIDI, PANEL_R reconciliation, TOUCH, TILES and LEDS.
 */
'use strict';
const FM1LINK = (() => {
 const BUTTONS=['OCT-','OCT+','FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC'];
 const DEFAULT_CFG={encoders:['select','presets','k1','k2','k3','k4','algorithm'],mode:'rel',keyBase:53};
 const L={cfg:Object.assign({},DEFAULT_CFG),last:{},log:[],ports:[],onEvent:()=>{},onChange:()=>{},access:null,master:[0,0],session:null,selected:null,connected:false,status:'idle'};
 try{const x=localStorage.getItem('m55.fm1link');if(x){const saved=JSON.parse(x);const old=['select','presets','algorithm','k1','k2','k3','k4'];if(JSON.stringify(saved.encoders)===JSON.stringify(old))saved.encoders=DEFAULT_CFG.encoders.slice();Object.assign(L.cfg,saved);}}catch(e){}
 const save=()=>{try{localStorage.setItem('m55.fm1link',JSON.stringify(L.cfg));}catch(e){}};
 const S=()=>window.RemoteFM1Session, P=()=>window.RemoteFM1Panel, R=()=>window.RemoteFM1PanelSync;
 const log=(s)=>{L.log.push(new Date().toLocaleTimeString()+' '+s);if(L.log.length>30)L.log.shift();L.onChange();};
 const outputs=()=>L.selected&&L.selected.output;
 function sendFrame(a){const o=outputs();if(!o)return false;try{o.send(a);return true;}catch(e){log('TX-fout '+e.message);return false;}}
 function panic(reason){
   L.last={}; if(L.session){L.session.masterMsb=null;L.session.sync=R().createState();}
   L.onEvent({type:'panic',reason:reason||'disconnect'});
   log('PANIC / toetsen vrijgegeven: '+(reason||'disconnect'));
 }
 function eventToUi(ev){
   if(!ev)return null;
   if(ev.type==='key')return {type:'key',on:ev.on,note:ev.note,vel:ev.velocity||100,k:ev.key};
   if(ev.type==='button')return {type:'btn',name:BUTTONS[ev.index],on:ev.on,index:ev.index};
   if(ev.type==='encoder')return {type:'enc',e:ev.index,name:L.cfg.encoders[ev.index],delta:ev.delta,mode:'rel'};
   if(ev.type==='master')return {type:'master',value:ev.value,adc:ev.adc};
   if(ev.type==='poly-aftertouch')return {type:'aftertouch',note:ev.note,key:ev.key,pressure:ev.pressure};
   return ev;
 }
 function dispatch(ev,raw){
   const ui=eventToUi(ev);if(!ui)return;
   if(L.session&&L.session.sync)R().applyMidiEvent(L.session.sync,ev,performance.now());
   L.onEvent(ui,raw);
 }
 function decodeMidi(d){
   const ev=P().decode(d,L.last);
   if(ev.type==='master-pending')return ev;
   if(ev.type==='ignored'||ev.type==='invalid')return ev;
   dispatch(ev,d);return ev;
 }
 function handleSysEx(d,port){
   const msg=S().decode(d);if(!msg.ok){log('Ongeldige RemoteFM1 SysEx ('+msg.error+')');return;}
   if(msg.command===S().CMD.FRAME_ACK){handleFrameAck(msg.body);return;}
   const out=S().receive(L.session.state,msg,sendFrame,performance.now());
   if(msg.command===S().CMD.HELLO_R){
     const h=L.session.state.hello;
     if(!h||!h.ok){log('HELLO_R ongeldig');return;}
     log('FM-1 gevonden · protocol '+h.protocol+' · firmware '+h.firmware+' · '+h.screenWidth+'×'+h.screenHeight);
     if(h.protocol!==2||h.screenWidth!==240||h.screenHeight!==240){L.status='incompatible';L.onChange();return;}
     if(L.session.state.state==='session-observed'){L.status='bezet';L.onChange();return;}
     L.session.state.requestedTouch=h.touch?3:0;
     S().startSession(L.session.state,sendFrame,performance.now());
     L.status='sessie starten';L.onChange();return;
   }
   for(const e of out){
     if(e.type==='session-active'){L.status='actief';L.connected=true;L.session.sync=R().createState();log('RemoteFM1-sessie actief');}
     else if(e.type==='session-lost'||e.type==='session-taken'){panic(e.type);L.status=e.type==='session-taken'?'overgenomen':'verbinding verloren';L.connected=false;}
     else if(e.type==='panel-snapshot'){
       const p=R().parsePanelR(e.body,L.session.state.hello.caps);
       const events=R().reconcile(L.session.sync,p,performance.now());
       for(const ev of events)dispatch(ev);
       L.session.touchFlags=p.flags&6;
       if(L.session.state.hello.touch&&(p.velocity!==L.session.touchRequestedVelocity||p.pressure!==L.session.touchRequestedPressure)){
         if(performance.now()-L.session.touchSentAt>300){sendFrame(S().encode(S().CMD.TOUCH,[L.session.state.requestedTouch]));L.session.touchSentAt=performance.now();}
       }
       L.session.panel=p;updateStatusFromPanel(p);
     }
   }
 }
 function updateStatusFromPanel(p){L.session.panel=p;L.onChange();}
 function handleFrameAck(body){
   const b=Array.from(body||[]);if(b.length!==12){log('FRAME_ACK met ongeldige lengte');return;}
   const frame=b[0]|(b[1]<<8),status=b[2];L.session.lastAck=frame;
   if(status&1)log('TILES decodefout frame '+frame);
   if(status&2){L.session.screenCache=null;log('FM-1 schermbuffer gereset');}
   L.session.frameInFlight=false;L.session.frameSentAt=0;L.session.nextFrame= (frame+1)&0xffff;
   if(L.session.pendingImage)L.session.pendingImage=true;
 }
 function scan(){
   L.ports=[];let candidates=[];
   L.access.inputs.forEach(inp=>{
     const out=L.access.outputs.get(inp.id)||Array.from(L.access.outputs.values()).find(o=>o.name===inp.name);
     const p={name:inp.name||inp.id,id:inp.id,state:inp.state,fm1:/fm-?1|m-?vave/i.test(inp.name||''),input:inp,output:out};
     L.ports.push(p);if(p.fm1&&out)candidates.push(p);
     inp.onmidimessage=e=>{
       const d=Array.from(e.data||[]);
       if(d[0]===0xF0){if(L.selected&&L.selected.id===p.id)handleSysEx(d,p);return;}
       if(L.selected&&L.selected.id===p.id){const ev=decodeMidi(d);if(ev.type!=='ignored')log('RX '+d.map(x=>x.toString(16).padStart(2,'0')).join(' ')+' '+ev.type);}
     };
   });
   if(L.selected&&(!L.selected.input||L.selected.input.state!=='connected')){
     if(L.session&&L.session.state.state!=='idle')S().endSession(L.session.state,sendFrame);
     panic('USB/BLE disconnect');L.selected=null;L.connected=false;L.status='disconnected';
   }
   L.onChange();
 }
 async function connect(){
   if(!navigator.requestMIDIAccess)return {ok:false,reason:/iPhone|iPad|iPod/.test(navigator.userAgent)?'ios':'nomidi'};
   try{L.access=await navigator.requestMIDIAccess({sysex:true});}catch(e){return {ok:false,reason:'denied',detail:e.message};}
   scan();L.access.onstatechange=scan;
   const candidate=L.ports.find(p=>p.fm1&&p.output&&p.state==='connected');
   if(!candidate)return {ok:false,reason:'no-fm1',ports:L.ports};
   L.selected=candidate;L.session={state:S().create({keepaliveMs:3000}),sync:R().createState(),touchSentAt:0,lastLedsAt:0,frameSentAt:0,touchRequestedVelocity:true,touchRequestedPressure:true,touchFlags:0,frame:1,frameInFlight:false,nextFrame:1,lastAck:0,screenCache:null,pendingImage:false,lastScreenAt:0,lastLedsAt:0};
   L.session.state.requestedTouch=3;L.status='FM-1 gevonden; HELLO verzenden';L.connected=false;
   sendFrame(S().helloRequest());log('HELLO verzonden naar '+candidate.name);
   if(L.timer)clearInterval(L.timer);
   L.timer=setInterval(()=>{
     if(!L.session)return;
     const ev=S().tick(L.session.state,sendFrame,performance.now());
     for(const x of ev){if(x.type==='session-lost'){panic('PANEL_R timeout');L.connected=false;L.status='timeout';}}
     if(L.session.state.state==='active'){sendLeds();if(L.session.frameInFlight&&L.session.frameSentAt&&performance.now()-L.session.frameSentAt>(L.session.frameTimeoutMs||2500)){L.session.frameInFlight=false;L.session.screenCache=null;L.session.frameSentAt=0;log('FRAME_ACK timeout; full screen resend');}}
   },100);
   return {ok:true,ports:L.ports,status:L.status};
 }
 function disconnect(){
   if(L.timer){clearInterval(L.timer);L.timer=null;}
   if(L.session&&L.session.state.state==='active')S().endSession(L.session.state,sendFrame);
   panic('host disconnect');L.session=null;L.selected=null;L.connected=false;L.status='idle';L.onChange();
 }
 function sendLeds(state){
   if(!L.connected||!L.session)return false;
   if(performance.now()-L.session.lastLedsAt<900)return false;
   const lit=Array(11).fill(0),mid=Array(11).fill(0),dim=Array(11).fill(0),faint=Array(11).fill(0);
   // RemoteFM1's documented matrix layout: ids 0..13 buttons, 14..40 keys.
   const map=[[-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1],[5,11,4,10,3,9,2,8,-1,-1,-1],[34,35,36,37,38,40,39,13,7,6,12],[23,24,25,26,27,28,29,30,31,32,33],[0,1,15,14,17,16,19,18,20,21,22],[-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1]];
   const set=(arr,id)=>{for(let row=1;row<5;row++)for(let col=0;col<11;col++)if(map[row][col]===id)arr[col]|=1<<row;};
   const p=L.session.panel||null,keys=p?p.keys:0,buttons=p?p.buttons:0;
   for(let k=0;k<27;k++)set((keys&(1<<k))?lit:faint,14+k);
   for(let b=0;b<14;b++)set((buttons&(1<<b))?lit:dim,b);
   const body=[...lit,...mid,...dim,...faint,(state&&state.play)?1:0];sendFrame(S().encode(0x11,body));L.session.lastLedsAt=performance.now();return true;
 }
 function pushScreen(ctx){
   if(!L.connected||!L.session||!ctx||!ctx.canvas||!ctx.getImageData)return false;
   const now=performance.now();if(now-L.session.lastScreenAt<250||L.session.frameInFlight)return false;
   L.session.lastScreenAt=now;
   let img;try{img=ctx.getImageData(0,0,240,240).data;}catch(e){return false;}
   const cache=L.session.screenCache||(L.session.screenCache=new Uint16Array(240*240));
   const changed=[];
   for(let ty=0;ty<15;ty++)for(let tx=0;tx<15;tx++){
     const px=tx*16,py=ty*16,pix=[];
     let dirty=false;
     for(let y=0;y<16;y++)for(let x=0;x<16;x++){
       const q=((py+y)*240+px+x)*4,r=img[q],g=img[q+1],b=img[q+2];
       const v=((r>>3)<<11)|((g>>2)<<5)|(b>>3),ix=(py+y)*240+px+x;
       pix.push(v>>8,v&255);if(cache[ix]!==v)dirty=true;cache[ix]=v;
     }
     if(dirty)changed.push({x:px,y:py,payload:pix});
   }
   if(!changed.length)return false;
   const frame=L.session.nextFrame, output=outputs();
   const bluetooth=!!L.session.state.hello.bluetooth;
   const interval=bluetooth?95:2;
   L.session.frameInFlight=true;L.session.frameSentAt=now;
   for(let i=0;i<changed.length;i++){
     const t=changed[i],body=[frame&255,frame>>8,i===changed.length-1?1:0,1,t.x,t.y,16,16,0,...t.payload];
     try{output.send(S().encode(0x12,body),now+i*interval);}catch(e){L.session.frameInFlight=false;L.session.screenCache=null;log('TILES TX-fout '+e.message);return false;}
   }
   L.session.frameTimeoutMs=Math.max(2500,changed.length*interval+2500);
   return true;
 }
 function decode(d,cfg,state){
   cfg=cfg||L.cfg;state=state||{};
   const st=d[0],cmd=st&0xf0,ch=(st&15)+1,a=d[1],b=d[2]||0;
   if(cmd===0x90||cmd===0x80){
     const on=cmd===0x90&&b>0;
     if(ch===16){const k=a-cfg.keyBase;return k>=0&&k<=26?{type:'key',on,note:a,vel:b||100,k}:{type:'unknown',why:'key out of 0..26'};}
     if(ch===15)return a<BUTTONS.length?{type:'btn',name:BUTTONS[a],on}:{type:'unknown',why:'button id'};
     return {type:'note',on,note:a,vel:b,ch};
   }
   if(cmd===0xb0){
     if(a>=16&&a<=22){const e=a-16,name=cfg.encoders[e];let delta;if(cfg.mode==='rel')delta=b<64?b:b-128;else{const prev=state['e'+e];delta=prev==null?0:b-prev;state['e'+e]=b;}return {type:'enc',e,name,delta,raw:b,mode:cfg.mode};}
     if(a===7){state.m=[b,state.m?state.m[1]:0];return {type:'master',value:(b*128+(state.m[1]||0))/16383};}
     if(a===39){state.m=[state.m?state.m[0]:0,b];return {type:'master',value:(state.m[0]*128+b)/16383};}
     if(a===1)return {type:'modwheel',value:b/127,ch};
   }
   if(cmd===0xe0)return {type:'bend',value:(((b<<7)|a)-8192)/8192,ch};
   return {type:'other',status:st};
 }
 function handle(d,name){const ev=decodeMidi(Array.from(d));log((name||'MIDI')+' '+(ev.type||'event'));return ev;}
 return {decode,handle,connect,disconnect,pushScreen,sendLeds,state:L,save, BUTTONS,DEFAULT_CFG};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=FM1LINK;

````

---

## FILE: `web/test/remotefm1-midi-worklet.html`

Blob SHA: `82e220c030dfab3e8471a4f3b7e84548ad7e67a0`

````text
<!doctype html>
<html lang="nl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#111318">
<title>M55 Pocket + RemoteFM1 — MIDI/Worklet test</title>
<style>
:root{color-scheme:dark;font:16px/1.45 system-ui,sans-serif;background:#111318;color:#edf0f4}
*{box-sizing:border-box}body{margin:0;padding:20px;max-width:760px;margin-inline:auto}
h1{font-size:1.35rem;margin:0 0 5px}p{color:#b6beca;margin:.35rem 0 1rem}
small{color:#aab3c0}.panel{background:#1b2029;border:1px solid #343c49;border-radius:12px;padding:15px;margin:14px 0}
.actions{display:flex;flex-wrap:wrap;gap:9px}
button{border:1px solid #657181;border-radius:8px;padding:11px 14px;background:#293342;color:#fff;font:inherit}
button.primary{background:#7d3148;border-color:#a04a64}button:disabled{opacity:.45}
.status{font-variant-numeric:tabular-nums;color:#c6d1df}
#log{height:220px;overflow:auto;white-space:pre-wrap;background:#090b0f;border-radius:8px;padding:12px;font:12px/1.5 ui-monospace,monospace;color:#c7e4d1}
.tag{display:inline-block;padding:2px 7px;border-radius:5px;background:#303846;color:#d8e0ea;font-size:.8rem}
</style>
</head>
<body>
<h1>M55 Pocket + RemoteFM1 Testpagina</h1>
<p>Testomgeving · AudioWorklet en RemoteFM1 panel-mode MIDI (bronmapping geverifieerd; sessie/SysEx nog niet gekoppeld)</p>
<p><span class="tag">Toetsen: ch.16</span> <span class="tag">Knoppen/encoders/master: ch.15</span> <span class="tag">Panel-mode protocol v2</span></p>

<section class="panel">
<h2>1. Audio engine</h2>
<div class="actions"><button id="start" class="primary">Start AudioContext &amp; Worklet</button><button id="stop">Stop audio</button></div>
<p id="audioStatus" class="status">Audio niet gestart.</p>
</section>

<section class="panel">
<h2>2. MIDI-noten · kanaal 16</h2>
<div class="actions"><button id="on">Note A4 On (Ch 16)</button><button id="off">Note A4 Off (Ch 16)</button></div>
<p class="status">A4 = MIDI 69 · Note On velocity 100 · Note Off velocity 0</p>
</section>

<section class="panel">
<h2>3. FM-1-knoppen · kanaal 15</h2>
<div class="actions"><button id="playPress">PLAY indrukken</button><button id="playRelease">PLAY loslaten</button><button id="recPress">REC indrukken</button><button id="recRelease">REC loslaten</button></div>
<p class="status">RemoteFM1-panel mode: Note On/Off, note = button-index 0–13.</p>
</section>

<section class="panel">
<h2>4. Encoders · kanaal 15</h2>
<div class="actions"><button id="cutPlus">Encoder 1 +5 (CC 16)</button><button id="cutMinus">Encoder 1 −5 (CC 16)</button><button id="resPlus">Encoder 2 +3 (CC 17)</button><button id="lfoPlus">Encoder 3 +2 (CC 18)</button></div>
<p id="paramStatus" class="status">Cutoff: — · Resonance: — · LFO: —</p>
</section>

<section class="panel">
<h2>5. 14-bit MASTER · kanaal 15</h2>
<div class="actions"><button id="master">Test MASTER ~80% (CC 7/39)</button></div>
<p id="masterStatus" class="status">Master: —</p>
</section>

<section class="panel">
<h2>6. WebMIDI</h2>
<p class="status">Browserondersteuning afhankelijk van platform; iOS Safari biedt doorgaans geen WebMIDI.</p>
</section>

<section class="panel">
<h2>WebMIDI-verbinding</h2>
<div class="actions"><button id="midi" class="primary">Probeer WebMIDI</button></div>
<p id="midiStatus" class="status">Nog niet verbonden.</p>
</section>

<section class="panel">
<h2>Log</h2>
<div id="log" role="log" aria-live="polite">Klaar om te starten...</div>
</section>

<script src="../m55-worklet.js"></script>
<script src="../remote-fm1-panel.js"></script>
<script src="../remote-fm1-panel-sync.js"></script>
<script src="../remote-fm1-session.js"></script>
<script>
(() => {
 'use strict';
 const $ = id => document.getElementById(id);
 const logEl = $('log');
 let ctx = null, worklet = null, gain = null, patch = null, midiAccess = null;
 let masterMsb = null, masterLsb = null;
 const fmt = n => Number(n).toFixed(3);
 function log(s){ const stamp = new Date().toLocaleTimeString(); logEl.textContent += '\n'+stamp+'  '+s; logEl.scrollTop=logEl.scrollHeight; }
 function status(s){ $('audioStatus').textContent=s; }
 function post(m){ if(!worklet){log('NIET VERWERKT: AudioWorklet is niet gestart.');return false;} worklet.port.postMessage(m); return true; }
 const panelState={masterMsb:null};
 function sendBytes(bytes, source='test'){
   const event=RemoteFM1Panel.decode(bytes,panelState);
   const d=Array.from(bytes||[]);
   log(source+' MIDI '+d.map(x=>Number(x).toString(16).padStart(2,'0')).join(' '));
   if(event.type==='invalid'){log('Ongeldig MIDI-pakket: '+event.reason);return;}
   if(event.type==='key'){
     post({t:event.on?'on':'off',note:event.note,vel:event.velocity});
     log((event.on?'Note On':'Note Off')+' · key '+event.key+' · note '+event.note+' · ch16');return;
   }
   if(event.type==='poly-aftertouch'){log('Poly-aftertouch · key '+event.key+' · pressure '+event.pressure);return;}
   if(event.type==='button'){
     log('Knop '+event.name+' ('+event.index+') '+(event.on?'INGEDRUKT':'losgelaten')+' · ch15');return;
   }
   if(event.type==='encoder'){
     if(!patch){log('Encoder ontvangen maar niet toegepast: start eerst de AudioWorklet.');return;}
     const names=['Cutoff','Resonance','LFO rate','Attack','Decay','Sustain','Release'];
     const delta=event.delta;
     switch(event.index){
       case 0: patch.cutoff=Math.max(20,Math.min(18000,patch.cutoff+delta*10));break;
       case 1: patch.res=Math.max(0,Math.min(.96,patch.res+delta*.01));break;
       case 2: patch.lfoHz=Math.max(.05,Math.min(40,patch.lfoHz+delta*.1));break;
       case 3: patch.attack=Math.max(.0005,Math.min(10,patch.attack+delta*.01));break;
       case 4: patch.decay=Math.max(.001,Math.min(10,patch.decay+delta*.01));break;
       case 5: patch.sustain=Math.max(0,Math.min(1,patch.sustain+delta*.01));break;
       case 6: patch.release=Math.max(.001,Math.min(10,patch.release+delta*.01));break;
     }
     applyPatch();
     log('Encoder '+(event.index+1)+' · CC '+event.cc+' · delta '+(delta>0?'+':'')+delta+' → '+names[event.index]);return;
   }
   if(event.type==='master-pending'){log('MASTER MSB ontvangen; wacht op CC 39 LSB.');return;}
   if(event.type==='master'){
     if(!patch){log('MASTER ontvangen maar niet toegepast: start eerst de AudioWorklet.');return;}
     patch.master=event.value;post({t:'patch',patch:{...patch}});
     $('masterStatus').textContent='Master: '+(event.value*100).toFixed(1)+'% · ADC '+event.adc+'/1023 · v14 '+event.v14;
     log('MASTER-paar → ADC '+event.adc+'/1023');return;
   }
   if(event.type==='ignored')log('Genegeerd: '+event.reason);
 }
 function sendNote(on){sendBytes([on?0x9f:0x8f,69,on?100:0]);}
 function applyPatch(){ if(post({t:'patch',patch:{...patch}})) $('paramStatus').textContent='Cutoff: '+Math.round(patch.cutoff)+' Hz · Resonance: '+fmt(patch.res)+' · LFO: '+fmt(patch.lfoHz)+' Hz'; }
 $('start').addEventListener('click',async()=>{
   if(ctx && ctx.state==='running') return;
   try{
     if(!ctx){const AC=window.AudioContext||window.webkitAudioContext;if(!AC)throw Error('AudioContext niet beschikbaar');ctx=new AC({latencyHint:'interactive'});}
     await ctx.resume();
     await ctx.audioWorklet.addModule('../m55-worklet.js');
     worklet=new AudioWorkletNode(ctx,'m55-processor',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[1]});
     gain=ctx.createGain();gain.gain.value=.35;worklet.connect(gain);gain.connect(ctx.destination);
     patch=M55.defaultPatch();worklet.port.onmessage=e=>{if(e.data&&e.data.t==='meter'){}};
     worklet.port.postMessage({t:'patch',patch});
     status('Audio actief · '+ctx.sampleRate+' Hz · AudioWorklet geladen.');
     $('start').disabled=true;log('AudioContext gestart ('+ctx.sampleRate+' Hz); m55-processor geregistreerd.');
   }catch(e){status('Fout: '+e.message);log('AUDIOFOUT: '+e.stack);}
 });
 $('stop').addEventListener('click',async()=>{if(ctx){if(worklet){post({t:'panic'});worklet.disconnect();worklet=null;}await ctx.close();ctx=null;status('Audio gestopt.');$('start').disabled=false;log('AudioContext gesloten.');}});
 $('on').addEventListener('click',()=>sendNote(true));
 $('off').addEventListener('click',()=>sendNote(false));
 $('playPress').addEventListener('click',()=>sendBytes([0x9e,12,127]));
 $('playRelease').addEventListener('click',()=>sendBytes([0x8e,12,0]));
 $('recPress').addEventListener('click',()=>sendBytes([0x9e,13,127]));
 $('recRelease').addEventListener('click',()=>sendBytes([0x8e,13,0]));
 $('cutPlus').addEventListener('click',()=>sendBytes([0xbe,16,69]));
 $('cutMinus').addEventListener('click',()=>sendBytes([0xbe,16,59]));
 $('resPlus').addEventListener('click',()=>sendBytes([0xbe,17,67]));
 $('lfoPlus').addEventListener('click',()=>sendBytes([0xbe,18,66]));
 $('master').addEventListener('click',()=>{const v=Math.round(.8*16383);sendBytes([0xbe,7,(v>>7)&127]);sendBytes([0xbe,39,v&127]);});
 $('midi').addEventListener('click',async()=>{
   if(!navigator.requestMIDIAccess){$('midiStatus').textContent='WebMIDI niet beschikbaar in deze browser (iOS Safari ondersteunt dit doorgaans niet).';log('WebMIDI API ontbreekt.');return;}
   try{
     midiAccess=await navigator.requestMIDIAccess({sysex:false});
     const scan=()=>{const inputs=[...midiAccess.inputs.values()];$('midiStatus').textContent=inputs.length?inputs.map(x=>x.name+' ('+x.state+')').join(' · '):'Geen MIDI-input gevonden.';inputs.forEach(input=>{input.onmidimessage=e=>{const d=e.data,cmd=d[0]&240,ch=(d[0]&15)+1,a=d[1],b=d[2]||0;log('MIDI IN '+[...d].map(x=>x.toString(16).padStart(2,'0')).join(' '));
       sendBytes([...d], 'WebMIDI');
     };});};
     midiAccess.onstatechange=scan;scan();log('WebMIDI toegang verleend.');
   }catch(e){$('midiStatus').textContent='WebMIDI fout: '+e.message;log('WEBMIDI-FOUT: '+e.message);}
 });
})();
</script>
</body>
</html>
````

---

## FILE: `tests/remotefm1-panel.test.js`

Blob SHA: `e98b09db2234a20442c8303712b7132cc6b2fa69`

````text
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

````

---

## FILE: `tests/remotefm1-panel-sync.test.js`

Blob SHA: `27e87218a48bc9b498fd2827c9fb5452174b2e3e`

````text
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
assert.deepStrictEqual(ev.map(x=>x.type),['key','encoder','master']);
// Correct the expected key correction on the next settled snapshot.
assert.strictEqual(state.keys&1,0);
console.log('PANEL_R parser/reconciliation tests passed');

````

---

## FILE: `tests/remotefm1-session.test.js`

Blob SHA: `77bc3cdc0b997037aa17a17050b36ef29722b790`

````text
'use strict';
const assert=require('node:assert/strict');
const S=require('../web/remote-fm1-session.js');
const raw=[0,1,127,128,255,42,99,201,3,4,5];
assert.deepEqual(S.unpack7(S.pack7(raw)),raw);
const frame=S.encode(S.CMD.SESSION,[1,0xB8,0x0B,1,2,3,4]);
assert.deepEqual(S.decode(frame),{ok:true,command:S.CMD.SESSION,body:[1,0xB8,0x0B,1,2,3,4]});
assert.equal(S.decode([0xF0,0,0xF7]).ok,false);
const hello=Array(67).fill(0);hello[16]=2;hello[51]=240;hello[53]=240;hello[55]=0;hello[56]=0x84;
const parsed=S.parseHelloR(hello);assert.equal(parsed.ok,true);assert.equal(parsed.protocol,2);assert.equal(parsed.screenWidth,240);
const s=S.create({hostId:0x12345678});s.hello=parsed;
const sent=[];S.startSession(s,x=>sent.push(S.decode(x)),100);
assert.equal(s.state,'starting');assert.equal(sent[0].command,S.CMD.SESSION);assert.equal(sent[0].body.length,7);
S.receive(s,{command:S.CMD.ACK,body:[]},x=>sent.push(S.decode(x)),120);
assert.equal(s.state,'active');assert.equal(sent.at(-1).command,S.CMD.PANEL_REQ);
const panel=Array(29).fill(0);panel[24]=1;panel[25]=0x78;panel[26]=0x56;panel[27]=0x34;panel[28]=0x12;
const ev=S.receive(s,{command:S.CMD.PANEL_R,body:panel},()=>{},200);assert.equal(ev[0].type,'panel-snapshot');
assert.equal(S.tick(s,x=>sent.push(S.decode(x)),800).length,0);assert.equal(sent.at(-1).command,S.CMD.PANEL_REQ);
assert.equal(S.tick(s,()=>{},1900)[0].reason,'panel-heartbeat-timeout');
console.log('RemoteFM1 session primitives: OK');

````

---

## FILE: `.github/workflows/remotefm1-tests.yml`

Blob SHA: `d93d0400ae974b8240072007d93db089385d11fb`

````text
name: RemoteFM1 protocol tests
on:
  pull_request:
    paths:
      - "web/fm1link.js"
      - "web/remote-fm1-session.js"
      - "web/fm1link.js"
      - "web/remote-fm1-session.js"
      - "web/remote-fm1-panel.js"
      - "tools/build_standalone.py"
      - "web/remote-fm1-panel-sync.js"
      - "tests/fm1link.test.js"
      - "tests/fm1link.test.js"
      - "tests/remotefm1-panel*.test.js"
      - "tests/remotefm1-session.test.js"
      - "tests/remotefm1-session.test.js"
      - ".github/workflows/remotefm1-tests.yml"
  push:
    branches:
      - main
      - "test/remotefm1-midi-worklet"
    paths:
      - "web/fm1link.js"
      - "web/remote-fm1-session.js"
      - "web/remote-fm1-panel.js"
      - "tools/build_standalone.py"
      - "web/remote-fm1-panel-sync.js"
      - "tests/remotefm1-panel*.test.js"
      - ".github/workflows/remotefm1-tests.yml"
jobs:
  panel-protocol:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-node@v4
        with:
          node-version: 20
      - name: Test MIDI panel decoder
        run: node tests/remotefm1-panel.test.js
      - name: Test PANEL_R parser and reconciliation
        run: node tests/remotefm1-panel-sync.test.js
      - name: Test RemoteFM1 session and SysEx framing
        run: node tests/remotefm1-session.test.js
      - name: Test FM-1 legacy MIDI API compatibility
        run: node tests/fm1link.test.js
      - name: Build standalone browser demo
        run: python tools/build_standalone.py


````

---

## FILE: `LICENSE`

Blob SHA: `14e2f777f6c395e7e04ab4aa306bbcc4b0c1120e`

````text
Mozilla Public License Version 2.0
==================================

1. Definitions
--------------

1.1. "Contributor"
    means each individual or legal entity that creates, contributes to
    the creation of, or owns Covered Software.

1.2. "Contributor Version"
    means the combination of the Contributions of others (if any) used
    by a Contributor and that particular Contributor's Contribution.

1.3. "Contribution"
    means Covered Software of a particular Contributor.

1.4. "Covered Software"
    means Source Code Form to which the initial Contributor has attached
    the notice in Exhibit A, the Executable Form of such Source Code
    Form, and Modifications of such Source Code Form, in each case
    including portions thereof.

1.5. "Incompatible With Secondary Licenses"
    means

    (a) that the initial Contributor has attached the notice described
        in Exhibit B to the Covered Software; or

    (b) that the Covered Software was made available under the terms of
        version 1.1 or earlier of the License, but not also under the
        terms of a Secondary License.

1.6. "Executable Form"
    means any form of the work other than Source Code Form.

1.7. "Larger Work"
    means a work that combines Covered Software with other material, in 
    a separate file or files, that is not Covered Software.

1.8. "License"
    means this document.

1.9. "Licensable"
    means having the right to grant, to the maximum extent possible,
    whether at the time of the initial grant or subsequently, any and
    all of the rights conveyed by this License.

1.10. "Modifications"
    means any of the following:

    (a) any file in Source Code Form that results from an addition to,
        deletion from, or modification of the contents of Covered
        Software; or

    (b) any new file in Source Code Form that contains any Covered
        Software.

1.11. "Patent Claims" of a Contributor
    means any patent claim(s), including without limitation, method,
    process, and apparatus claims, in any patent Licensable by such
    Contributor that would be infringed, but for the grant of the
    License, by the making, using, selling, offering for sale, having
    made, import, or transfer of either its Contributions or its
    Contributor Version.

1.12. "Secondary License"
    means either the GNU General Public License, Version 2.0, the GNU
    Lesser General Public License, Version 2.1, the GNU Affero General
    Public License, Version 3.0, or any later versions of those
    licenses.

1.13. "Source Code Form"
    means the form of the work preferred for making modifications.

1.14. "You" (or "Your")
    means an individual or a legal entity exercising rights under this
    License. For legal entities, "You" includes any entity that
    controls, is controlled by, or is under common control with You. For
    purposes of this definition, "control" means (a) the power, direct
    or indirect, to cause the direction or management of such entity,
    whether by contract or otherwise, or (b) ownership of more than
    fifty percent (50%) of the outstanding shares or beneficial
    ownership of such entity.

2. License Grants and Conditions
--------------------------------

2.1. Grants

Each Contributor hereby grants You a world-wide, royalty-free,
non-exclusive license:

(a) under intellectual property rights (other than patent or trademark)
    Licensable by such Contributor to use, reproduce, make available,
    modify, display, perform, distribute, and otherwise exploit its
    Contributions, either on an unmodified basis, with Modifications, or
    as part of a Larger Work; and

(b) under Patent Claims of such Contributor to make, use, sell, offer
    for sale, have made, import, and otherwise transfer either its
    Contributions or its Contributor Version.

2.2. Effective Date

The licenses granted in Section 2.1 with respect to any Contribution
become effective for each Contribution on the date the Contributor first
distributes such Contribution.

2.3. Limitations on Grant Scope

The licenses granted in this Section 2 are the only rights granted under
this License. No additional rights or licenses will be implied from the
distribution or licensing of Covered Software under this License.
Notwithstanding Section 2.1(b) above, no patent license is granted by a
Contributor:

(a) for any code that a Contributor has removed from Covered Software;
    or

(b) for infringements caused by: (i) Your and any other third party's
    modifications of Covered Software, or (ii) the combination of its
    Contributions with other software (except as part of its Contributor
    Version); or

(c) under Patent Claims infringed by Covered Software in the absence of
    its Contributions.

This License does not grant any rights in the trademarks, service marks,
or logos of any Contributor (except as may be necessary to comply with
the notice requirements in Section 3.4).

2.4. Subsequent Licenses

No Contributor makes additional grants as a result of Your choice to
distribute the Covered Software under a subsequent version of this
License (see Section 10.2) or under the terms of a Secondary License (if
permitted under the terms of Section 3.3).

2.5. Representation

Each Contributor represents that the Contributor believes its
Contributions are its original creation(s) or it has sufficient rights
to grant the rights to its Contributions conveyed by this License.

2.6. Fair Use

This License is not intended to limit any rights You have under
applicable copyright doctrines of fair use, fair dealing, or other
equivalents.

2.7. Conditions

Sections 3.1, 3.2, 3.3, and 3.4 are conditions of the licenses granted
in Section 2.1.

3. Responsibilities
-------------------

3.1. Distribution of Source Form

All distribution of Covered Software in Source Code Form, including any
Modifications that You create or to which You contribute, must be under
the terms of this License. You must inform recipients that the Source
Code Form of the Covered Software is governed by the terms of this
License, and how they can obtain a copy of this License. You may not
attempt to alter or restrict the recipients' rights in the Source Code
Form.

3.2. Distribution of Executable Form

If You distribute Covered Software in Executable Form then:

(a) such Covered Software must also be made available in Source Code
    Form, as described in Section 3.1, and You must inform recipients of
    the Executable Form how they can obtain a copy of such Source Code
    Form by reasonable means in a timely manner, at a charge no more
    than the cost of distribution to the recipient; and

(b) You may distribute such Executable Form under the terms of this
    License, or sublicense it under different terms, provided that the
    license for the Executable Form does not attempt to limit or alter
    the recipients' rights in the Source Code Form under this License.

3.3. Distribution of a Larger Work

You may create and distribute a Larger Work under terms of Your choice,
provided that You also comply with the requirements of this License for
the Covered Software. If the Larger Work is a combination of Covered
Software with a work governed by one or more Secondary Licenses, and the
Covered Software is not Incompatible With Secondary Licenses, this
License permits You to additionally distribute such Covered Software
under the terms of such Secondary License(s), so that the recipient of
the Larger Work may, at their option, further distribute the Covered
Software under the terms of either this License or such Secondary
License(s).

3.4. Notices

You may not remove or alter the substance of any license notices
(including copyright notices, patent notices, disclaimers of warranty,
or limitations of liability) contained within the Source Code Form of
the Covered Software, except that You may alter any license notices to
the extent required to remedy known factual inaccuracies.

3.5. Application of Additional Terms

You may choose to offer, and to charge a fee for, warranty, support,
indemnity or liability obligations to one or more recipients of Covered
Software. However, You may do so only on Your own behalf, and not on
behalf of any Contributor. You must make it absolutely clear that any
such warranty, support, indemnity, or liability obligation is offered by
You alone, and You hereby agree to indemnify every Contributor for any
liability incurred by such Contributor as a result of warranty, support,
indemnity or liability terms You offer. You may include additional
disclaimers of warranty and limitations of liability specific to any
jurisdiction.

4. Inability to Comply Due to Statute or Regulation
---------------------------------------------------

If it is impossible for You to comply with any of the terms of this
License with respect to some or all of the Covered Software due to
statute, judicial order, or regulation then You must: (a) comply with
the terms of this License to the maximum extent possible; and (b)
describe the limitations and the code they affect. Such description must
be placed in a text file included with all distributions of the Covered
Software under this License. Except to the extent prohibited by statute
or regulation, such description must be sufficiently detailed for a
recipient of ordinary skill to be able to understand it.

5. Termination
--------------

5.1. The rights granted under this License will terminate automatically
if You fail to comply with any of its terms. However, if You become
compliant, then the rights granted under this License from a particular
Contributor are reinstated (a) provisionally, unless and until such
Contributor explicitly and finally terminates Your grants, and (b) on an
ongoing basis, if such Contributor fails to notify You of the
non-compliance by some reasonable means prior to 60 days after You have
come back into compliance. Moreover, Your grants from a particular
Contributor are reinstated on an ongoing basis if such Contributor
notifies You of the non-compliance by some reasonable means, this is the
first time You have received notice of non-compliance with this License
from such Contributor, and You become compliant prior to 30 days after
Your receipt of the notice.

5.2. If You initiate litigation against any entity by asserting a patent
infringement claim (excluding declaratory judgment actions,
counter-claims, and cross-claims) alleging that a Contributor Version
directly or indirectly infringes any patent, then the rights granted to
You by any and all Contributors for the Covered Software under Section
2.1 of this License shall terminate.

5.3. In the event of termination under Sections 5.1 or 5.2 above, all
end user license agreements (excluding distributors and resellers) which
have been validly granted by You or Your distributors under this License
prior to termination shall survive termination.

************************************************************************
*                                                                      *
*  6. Disclaimer of Warranty                                           *
*  -------------------------                                           *
*                                                                      *
*  Covered Software is provided under this License on an "as is"       *
*  basis, without warranty of any kind, either expressed, implied, or  *
*  statutory, including, without limitation, warranties that the       *
*  Covered Software is free of defects, merchantable, fit for a        *
*  particular purpose or non-infringing. The entire risk as to the     *
*  quality and performance of the Covered Software is with You.        *
*  Should any Covered Software prove defective in any respect, You     *
*  (not any Contributor) assume the cost of any necessary servicing,   *
*  repair, or correction. This disclaimer of warranty constitutes an   *
*  essential part of this License. No use of any Covered Software is   *
*  authorized under this License except under this disclaimer.         *
*                                                                      *
************************************************************************

************************************************************************
*                                                                      *
*  7. Limitation of Liability                                          *
*  --------------------------                                          *
*                                                                      *
*  Under no circumstances and under no legal theory, whether tort      *
*  (including negligence), contract, or otherwise, shall any           *
*  Contributor, or anyone who distributes Covered Software as          *
*  permitted above, be liable to You for any direct, indirect,         *
*  special, incidental, or consequential damages of any character      *
*  including, without limitation, damages for lost profits, loss of    *
*  goodwill, work stoppage, computer failure or malfunction, or any    *
*  and all other commercial damages or losses, even if such party      *
*  shall have been informed of the possibility of such damages. This   *
*  limitation of liability shall not apply to liability for death or   *
*  personal injury resulting from such party's negligence to the       *
*  extent applicable law prohibits such limitation. Some               *
*  jurisdictions do not allow the exclusion or limitation of           *
*  incidental or consequential damages, so this exclusion and          *
*  limitation may not apply to You.                                    *
*                                                                      *
************************************************************************

8. Litigation
-------------

Any litigation relating to this License may be brought only in the
courts of a jurisdiction where the defendant maintains its principal
place of business and such litigation shall be governed by laws of that
jurisdiction, without reference to its conflict-of-law provisions.
Nothing in this Section shall prevent a party's ability to bring
cross-claims or counter-claims.

9. Miscellaneous
----------------

This License represents the complete agreement concerning the subject
matter hereof. If any provision of this License is held to be
unenforceable, such provision shall be reformed only to the extent
necessary to make it enforceable. Any law or regulation which provides
that the language of a contract shall be construed against the drafter
shall not be used to construe this License against a Contributor.

10. Versions of the License
---------------------------

10.1. New Versions

Mozilla Foundation is the license steward. Except as provided in Section
10.3, no one other than the license steward has the right to modify or
publish new versions of this License. Each version will be given a
distinguishing version number.

10.2. Effect of New Versions

You may distribute the Covered Software under the terms of the version
of the License under which You originally received the Covered Software,
or under the terms of any subsequent version published by the license
steward.

10.3. Modified Versions

If you create software not governed by this License, and you want to
create a new license for such software, you may create and use a
modified version of this License if you rename the license and remove
any references to the name of the license steward (except to note that
such modified license differs from this License).

10.4. Distributing Source Code Form that is Incompatible With Secondary
Licenses

If You choose to distribute Source Code Form that is Incompatible With
Secondary Licenses under the terms of this version of the License, the
notice described in Exhibit B of this License must be attached.

Exhibit A - Source Code Form License Notice
-------------------------------------------

  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.

If it is not possible or desirable to put the notice in a particular
file, then You may include the notice in a location (such as a LICENSE
file in a relevant directory) where a recipient would be likely to look
for such a notice.

You may add additional accurate notices of copyright ownership.

Exhibit B - "Incompatible With Secondary Licenses" Notice
---------------------------------------------------------

  This Source Code Form is "Incompatible With Secondary Licenses", as
  defined by the Mozilla Public License, v. 2.0.

````

---

