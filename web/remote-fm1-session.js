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
