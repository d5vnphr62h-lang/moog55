/* RemoteFM1 production opt-in bridge. SysEx is never requested by ordinary MIDI connect. */
(function(root){
 'use strict';
 function create(options){
  const o=options||{}, FM=o.fm1link||root.FM1LINK, Runtime=o.runtime||root.RemoteFM1RuntimeAdapter;
  const nav=o.navigator||root.navigator, emitToUi=o.emit||((ev)=>FM&&FM.state&&FM.state.onEvent&&FM.state.onEvent(ev));
  const setTimer=o.setInterval||root.setInterval, clearTimer=o.clearInterval||root.clearInterval;
  const clock=o.now||(()=>Date.now()), handshakeMs=o.handshakeMs||3000;
  let startedAt=0,adapter=null, access=null, input=null, output=null, previousHandler=null, timer=null, held=new Map(), status='idle';
  function releaseHeld(reason){
   for(const [note,vel] of held){ emitToUi({type:'key',on:false,note,vel:0,source:'remotefm1-'+reason}); }
   held.clear();
  }
  function stop(reason){
   const wasRunning=!!adapter;
   if(FM&&FM.state)FM.state.claimedInputId=null;
   if(timer!==null){clearTimer(timer);timer=null;}
   releaseHeld(reason||'disconnect');
   const active=adapter;adapter=null;
   if(active) active.disconnect();
   if(input && input.onmidimessage===null && previousHandler) input.onmidimessage=previousHandler;
   input=null;output=null;previousHandler=null;status='idle';
   if(wasRunning&&typeof o.onStop==='function')o.onStop(reason||'disconnect');
   return {ok:true,status,reason:reason||'disconnect'};
  }
  async function enable(){
   if(adapter)return {ok:true,status};
   if(!nav||typeof nav.requestMIDIAccess!=='function')return {ok:false,reason:'web-midi-unavailable'};
   let granted;
   try{granted=await Runtime.createAdapter().requestAccess(nav);}
   catch(e){return {ok:false,reason:'sysex-denied',detail:String(e&&e.name||e)};}
   const inputs=Array.from(granted.inputs&&granted.inputs.values?granted.inputs.values():[]);
   const outputs=Array.from(granted.outputs&&granted.outputs.values?granted.outputs.values():[]);
   const wantedIn=FM&&FM.state&&FM.state.cfg&&FM.state.cfg.inputId;
   const wantedOut=FM&&FM.state&&FM.state.cfg&&FM.state.cfg.outputId;
   input=inputs.find(p=>p.id===wantedIn&&p.state!=='disconnected') || (inputs.length===1?inputs[0]:null);
   output=outputs.find(p=>p.id===wantedOut&&p.state!=='disconnected') || (outputs.length===1?outputs[0]:null);
   if(!input){input=null;return {ok:false,reason:'select-unambiguous-input'};}
   if(!output){input=null;return {ok:false,reason:'select-unambiguous-output'};}
   access=granted;previousHandler=input.onmidimessage;
   adapter=Runtime.createAdapter({
    emit(ev){
     if(ev.type==='key'){
      if(ev.on)held.set(ev.note,ev.vel||100);else held.delete(ev.note);
     }
     if(ev.type==='session-lost'||ev.type==='session-taken'||ev.type==='protocol-error'){
      if(ev.type!=='protocol-error')releaseHeld(ev.type);
      if(ev.type==='session-lost'||ev.type==='session-taken')stop(ev.type);
     }
     emitToUi(ev);
     if(ev.type==='session-active'&&typeof o.onActive==='function')o.onActive();
    },
    onOrdinary(bytes){if(FM&&typeof FM.handle==='function')FM.handle(bytes,input&&input.name);},
    onState:s=>{if(adapter)status=s.state;}
   });
   // Release notes FM1LINK may still hold, then stop it from processing the same device.
   if(FM&&FM.state){FM.state.claimedInputId=input.id;if(typeof FM.state.onDisconnect==='function')FM.state.onDisconnect();}
   startedAt=clock();
   adapter.connect(input,output);
   granted.onstatechange=()=>{
    if(input&&input.state==='disconnected')stop('input-disconnect');
    else if(output&&output.state==='disconnected')stop('output-disconnect');
   };
   timer=setTimer(()=>{
    if(!adapter)return;
    if(adapter.state!=='active'&&clock()-startedAt>handshakeMs){stop('handshake-timeout');return;}
    adapter.tick(clock());
   },250);
   status='starting';
   return {ok:true,status,input:input.name||input.id,output:output&& (output.name||output.id)||null};
  }
  return {enable,disable:()=>stop('user-disconnect'),get status(){return status;},get heldCount(){return held.size;}};
 }
 if(root.document){
  const button=root.document.getElementById('btn-remotefm1');
  if(button){
   const show=(text,pressed)=>{button.textContent=text;button.setAttribute('aria-pressed',String(pressed));};
   const controller=create({
    onActive:()=>show('RemoteFM1 SysEx actief',true),
    onStop:reason=>show(reason==='user-disconnect'?'RemoteFM1 SysEx opt-in':'RemoteFM1: '+reason,false)
   });
   button.addEventListener('click',async()=>{
    button.disabled=true;
    try{
     if(controller.status!=='idle')controller.disable();
     else{
      const result=await controller.enable();
      if(!result.ok)show('RemoteFM1: '+result.reason,false);
      else if(button.textContent!=='RemoteFM1 SysEx actief')show('RemoteFM1 verbinden…',true);
     }
    }catch(e){button.textContent='RemoteFM1: fout';}
    finally{button.disabled=false;}
   });
  }
 }
 root.RemoteFM1Production={create};
 if(typeof module!=='undefined'&&module.exports)module.exports=root.RemoteFM1Production;
})(typeof globalThis!=='undefined'?globalThis:this);
