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
