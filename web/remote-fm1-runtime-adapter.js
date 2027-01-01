/* RemoteFM1 main-thread runtime adapter.
 * Keeps SysEx/session handling outside the AudioWorklet and emits the
 * established FM1LINK UI event vocabulary. SPDX-License-Identifier: MPL-2.0
 */
(function(root){
  'use strict';
  function createAdapter(options){
    const o=options||{}, Session=o.session||root.RemoteFM1Session,
      Panel=o.panel||root.RemoteFM1Panel, Sync=o.panelSync||root.RemoteFM1PanelSync;
    if(!Session||!Panel||!Sync) throw new Error('RemoteFM1 protocol modules required');
    const encoderNames=Array.isArray(o.encoderNames)&&o.encoderNames.length===7?o.encoderNames:['select','algorithm','presets','k1','k2','k3','k4'];
    const emit=typeof o.emit==='function'?o.emit:()=>{},
      onOrdinary=typeof o.onOrdinary==='function'?o.onOrdinary:()=>{},
      onState=typeof o.onState==='function'?o.onState:()=>{},
      now=typeof o.now==='function'?o.now:()=>Date.now();
    const session=Session.create(o.sessionOptions||{}), panelState=Sync.createState(o.settleMs);
    let input=null,output=null,handler=null,enabled=false;
    function state(reason){onState({state:session.state,reason:reason||null});}
    function send(frame){
      if(!output||typeof output.send!=='function'){emit({type:'protocol-error',reason:'no-midi-output'});return false;}
      try{output.send(frame);return true;}catch(e){emit({type:'protocol-error',reason:'midi-send-failed',detail:String(e&&e.message||e)});return false;}
    }
    function normalize(ev){
      if(!ev||['ignored','invalid','master-pending','unknown','other'].includes(ev.type))return null;
      if(ev.type==='key')return {type:'key',on:!!ev.on,note:ev.note,vel:ev.velocity||100,k:ev.key,key:ev.key};
      if(ev.type==='button')return {type:'btn',name:ev.name||Panel.BUTTONS[ev.index],on:!!ev.on};
      if(ev.type==='encoder')return {type:'enc',e:ev.index,name:encoderNames[ev.index],delta:ev.delta,mode:'rel64'};
      if(ev.type==='master')return {type:'master',value:ev.value,adc:ev.adc};
      if(ev.type==='poly-aftertouch')return {type:'poly-aftertouch',note:ev.note,pressure:ev.pressure};
      return ev;
    }
    function handleSysEx(data){
      let decoded;
      try{decoded=Session.decode(Array.from(data));}catch(e){emit({type:'protocol-error',reason:'sysex-decode-failed'});return;}
      if(!decoded.ok){emit({type:'protocol-error',reason:decoded.error||'invalid-sysex'});return;}
      const events=Session.receive(session,decoded,send,now())||[];
      for(const event of events){
        if(event.type==='panel-snapshot'){
          const parsed=Sync.parsePanelR(event.body,session.hello&&session.hello.caps||0);
          if(!parsed.ok){emit({type:'protocol-error',reason:'panel-r-'+parsed.error});continue;}
          for(const item of Sync.reconcile(panelState,parsed,now()))emit(normalize(item));
        }else emit(event);
      }
      state('sysex');
      if(decoded.command===Session.CMD.HELLO_R&&session.hello&&session.hello.ok&&session.state==='discovered'){
        try{Session.startSession(session,send,now());state('session-start');}catch(e){emit({type:'protocol-error',reason:'session-start-failed',detail:String(e&&e.message||e)});}
      }
    }
    function handleMessage(data){
      const bytes=Array.from(data||[]);
      if(!bytes.length)return;
      if(bytes[0]===0xF0){handleSysEx(bytes);return;}
      const decoded=Panel.decode(bytes,panelState);
      const event=normalize(decoded);
      if(event){Sync.applyMidiEvent(panelState,decoded,now());emit(event);}
      else onOrdinary(bytes,decoded);
    }
    function connect(midiInput,midiOutput){
      if(!midiInput||typeof midiInput!=='object')throw new Error('MIDI input required');
      disconnect();
      input=midiInput;output=midiOutput||null;enabled=true;
      handler=e=>handleMessage(e&&e.data);
      input.onmidimessage=handler;
      send(Session.helloRequest());
      state('connect');
      return true;
    }
    function tick(at){
      if(!enabled)return [];
      const events=Session.tick(session,send,at==null?now():at)||[];
      for(const event of events)emit(event);
      if(events.length)state('tick');
      return events;
    }
    function disconnect(){
      if(session.state==='active'||session.state==='starting')Session.endSession(session,send);
      if(input&&input.onmidimessage===handler)input.onmidimessage=null;
      input=null;output=null;handler=null;enabled=false;
      state('disconnect');
    }
    function requestAccess(nav){
      const n=nav||root.navigator;
      if(!n||typeof n.requestMIDIAccess!=='function')return Promise.reject(new Error('Web MIDI unavailable'));
      return n.requestMIDIAccess({sysex:true});
    }
    return {connect,disconnect,tick,handleMessage,requestAccess,
      get state(){return session.state;},get enabled(){return enabled;},
      get panelState(){return panelState;}};
  }
  root.RemoteFM1RuntimeAdapter={createAdapter};
  if(typeof module!=='undefined'&&module.exports)module.exports=root.RemoteFM1RuntimeAdapter;
})(typeof globalThis!=='undefined'?globalThis:this);
