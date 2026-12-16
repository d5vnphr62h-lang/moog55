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
   /* The next render pass compares against screenCache; a reset ACK clears that cache above. */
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
   L.selected=candidate;L.session={state:S().create({keepaliveMs:3000}),sync:R().createState(),touchSentAt:0,frameSentAt:0,touchRequestedVelocity:true,touchRequestedPressure:true,touchFlags:0,frame:1,frameInFlight:false,nextFrame:1,lastAck:0,screenCache:null,pendingImage:false,lastScreenAt:0,lastLedsAt:0};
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
