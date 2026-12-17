/* M55 canonical module graph schema v1.
 * This is the structural source of truth for module instances and typed edges.
 * It validates/serializes patches; it is NOT yet the AudioWorklet DSP compiler.
 */
'use strict';
(function(root){
 const TYPES = {
  '921':{name:'921 VCO',provenance:'MOOG_ORIGINAL',ports:{out:{dir:'out',signals:['AUDIO','CV']},sine:{dir:'out',signals:['AUDIO']},triangle:{dir:'out',signals:['AUDIO']},saw:{dir:'out',signals:['AUDIO']},rect:{dir:'out',signals:['AUDIO']},fm:{dir:'in',signals:['CV']},pwm:{dir:'in',signals:['CV']},sync:{dir:'in',signals:['TRIGGER']}}},
  '921A':{name:'921A Oscillator Driver',provenance:'MOOG_ORIGINAL',ports:{freq:{dir:'in',signals:['CV']},width:{dir:'in',signals:['CV']},freqBus:{dir:'out',signals:['CV']},widthBus:{dir:'out',signals:['CV']}}},
  '921B':{name:'921B Banked VCO',provenance:'MOOG_ORIGINAL',ports:{out:{dir:'out',signals:['AUDIO','CV']},sine:{dir:'out',signals:['AUDIO']},triangle:{dir:'out',signals:['AUDIO']},saw:{dir:'out',signals:['AUDIO']},rect:{dir:'out',signals:['AUDIO']},fmAC:{dir:'in',signals:['AUDIO']},fmDC:{dir:'in',signals:['CV']},pwm:{dir:'in',signals:['CV']},sync:{dir:'in',signals:['TRIGGER']},freqBus:{dir:'in',signals:['CV']},widthBus:{dir:'in',signals:['CV']}}},
  '903A':{name:'903A Random Signal Generator',provenance:'MOOG_ORIGINAL',ports:{out:{dir:'out',signals:['AUDIO','CV']}}},
  '904A':{name:'904A Low Pass Filter',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['AUDIO']},cutoff:{dir:'in',signals:['CV']},out:{dir:'out',signals:['AUDIO']}}},
  '904B':{name:'904B High Pass Filter',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['AUDIO']},cutoff:{dir:'in',signals:['CV']},out:{dir:'out',signals:['AUDIO']}}},
  '914':{name:'914 Fixed Filter Bank',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['AUDIO']},out:{dir:'out',signals:['AUDIO']}}},
  '902':{name:'902 Voltage Controlled Amplifier',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['AUDIO']},gain:{dir:'in',signals:['CV']},out:{dir:'out',signals:['AUDIO']}}},
  '911':{name:'911 Envelope Generator',provenance:'MOOG_ORIGINAL',ports:{trigger:{dir:'in',signals:['S_TRIGGER','TRIGGER']},out:{dir:'out',signals:['CV']}}},
  '911A':{name:'911A Dual Trigger Delay',provenance:'MOOG_ORIGINAL',ports:{trigger1:{dir:'in',signals:['TRIGGER']},trigger2:{dir:'in',signals:['TRIGGER']},out1:{dir:'out',signals:['TRIGGER']},out2:{dir:'out',signals:['TRIGGER']}}},
  '960':{name:'960 Sequential Controller',provenance:'MOOG_ORIGINAL',ports:{clock:{dir:'in',signals:['TRIGGER']},cv1:{dir:'out',signals:['CV']},cv2:{dir:'out',signals:['CV']},cv3:{dir:'out',signals:['CV']},trigger:{dir:'out',signals:['TRIGGER']}}},
  '961':{name:'961 Interface',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['GATE','TRIGGER']},sTrigger:{dir:'out',signals:['S_TRIGGER']}}},
  '962':{name:'962 Sequential Switch',provenance:'MOOG_ORIGINAL',ports:{in1:{dir:'in',signals:['CV','AUDIO']},in2:{dir:'in',signals:['CV','AUDIO']},select:{dir:'in',signals:['TRIGGER']},out:{dir:'out',signals:['CV','AUDIO']}}},
  '951':{name:'951 Keyboard Controller',provenance:'MOOG_ORIGINAL',ports:{pitch:{dir:'out',signals:['CV']},gate:{dir:'out',signals:['GATE']}}},
  '992':{name:'992 Control Voltages',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['CV']},out:{dir:'out',signals:['CV']}}},
  '993':{name:'993 Trigger and Envelope Voltages',provenance:'MOOG_ORIGINAL',ports:{trigger:{dir:'in',signals:['TRIGGER','GATE']},env:{dir:'out',signals:['CV']},triggerOut:{dir:'out',signals:['TRIGGER']}}},
  '994':{name:'994 Dual Multiples',provenance:'MOOG_ORIGINAL',ports:{in1:{dir:'in',signals:['AUDIO','CV','GATE','TRIGGER','S_TRIGGER']},out1a:{dir:'out',signals:['AUDIO','CV','GATE','TRIGGER','S_TRIGGER']},out1b:{dir:'out',signals:['AUDIO','CV','GATE','TRIGGER','S_TRIGGER']},in2:{dir:'in',signals:['AUDIO','CV','GATE','TRIGGER','S_TRIGGER']},out2a:{dir:'out',signals:['AUDIO','CV','GATE','TRIGGER','S_TRIGGER']},out2b:{dir:'out',signals:['AUDIO','CV','GATE','TRIGGER','S_TRIGGER']}}},
  '995':{name:'995 Attenuator',provenance:'MOOG_ORIGINAL',ports:{in:{dir:'in',signals:['CV']},out:{dir:'out',signals:['CV']}}},
  'CP3A':{name:'CP3A Mixer',provenance:'MOOG_ORIGINAL_FAMILY',ports:{in1:{dir:'in',signals:['AUDIO']},in2:{dir:'in',signals:['AUDIO']},in3:{dir:'in',signals:['AUDIO']},in4:{dir:'in',signals:['AUDIO']},out:{dir:'out',signals:['AUDIO']}}}
 };
 const ORIGINAL_COUNTS={'921':1,'921A':2,'921B':6,'903A':1,'904A':1,'904B':1,'914':1,'902':5,'911':5,'911A':1,'960':1,'961':1,'962':1,'951':1,'992':1,'993':1,'994':1,'995':1};
 const own=(o,k)=>Object.prototype.hasOwnProperty.call(o,k);
 function emptyGraph(){return {schema:'m55-module-graph/1',instances:[],edges:[]};}
 function port(typeId,portId){const t=TYPES[typeId];return t&&t.ports[portId];}
 function validate(g){
  const errors=[];
  if(!g||g.schema!=='m55-module-graph/1')return ['schema must be m55-module-graph/1'];
  if(!Array.isArray(g.instances)||!Array.isArray(g.edges))return ['instances and edges must be arrays'];
  const ids=new Map();
  for(const x of g.instances){
   if(!x||typeof x.id!=='string'||!x.id.trim()){errors.push('instance id missing');continue;}
   if(ids.has(x.id))errors.push('duplicate instance id '+x.id);else ids.set(x.id,x);
   if(!own(TYPES,x.type))errors.push('unknown module type '+x.type+' on '+x.id);
   if(!x.params||typeof x.params!=='object'||Array.isArray(x.params))errors.push('instance params must be object: '+x.id);
  }
  const edgeIds=new Set();
  for(const e of g.edges){
   if(!e||typeof e.id!=='string'||!e.id.trim()){errors.push('edge id missing');continue;}
   if(edgeIds.has(e.id))errors.push('duplicate edge id '+e.id);edgeIds.add(e.id);
   const s=ids.get(e.from&&e.from.instance),d=ids.get(e.to&&e.to.instance);
   if(!s||!d){errors.push('edge '+e.id+' references missing instance');continue;}
   const sp=port(s.type,e.from.port),dp=port(d.type,e.to.port);
   if(!sp)errors.push('edge '+e.id+' unknown source port '+s.type+'.'+e.from.port);
   if(!dp)errors.push('edge '+e.id+' unknown destination port '+d.type+'.'+e.to.port);
   if(!sp||!dp)continue;
   if(sp.dir!=='out'||dp.dir!=='in')errors.push('edge '+e.id+' direction must be output to input');
   if(!sp.signals.includes(e.signal)||!dp.signals.includes(e.signal))errors.push('edge '+e.id+' incompatible signal '+e.signal);
   if(!Number.isFinite(e.amount)||e.amount < -1 || e.amount > 1)errors.push('edge '+e.id+' amount must be finite and in [-1,1]');
  }
  return errors;
 }
 function addInstance(g,type,id,params){
  if(!own(TYPES,type))throw Error('unknown module type '+type);
  if(g.instances.some(x=>x.id===id))throw Error('duplicate instance id '+id);
  const x={id,type,params:Object.assign({},params||{})};g.instances.push(x);return x;
 }
 function connect(g,id,fromInstance,fromPort,toInstance,toPort,signal,amount=1){
  const e={id,from:{instance:fromInstance,port:fromPort},to:{instance:toInstance,port:toPort},signal,amount};
  g.edges.push(e);const errors=validate(g);if(errors.length){g.edges.pop();throw Error(errors.join('; '));}return e;
 }
 function disconnect(g,id){const i=g.edges.findIndex(e=>e.id===id);if(i<0)return false;g.edges.splice(i,1);return true;}
 function originalInventory(){
  const g=emptyGraph();let n=0;
  for(const [type,count] of Object.entries(ORIGINAL_COUNTS))for(let i=1;i<=count;i++)addInstance(g,type,type+'-'+i,{});
  return g;
 }
 function fanOut(g,instance,portId){return g.edges.filter(e=>e.from.instance===instance&&e.from.port===portId).map(e=>({instance:e.to.instance,port:e.to.port,signal:e.signal,amount:e.amount}));}
 function attenuate(value,amount){if(!Number.isFinite(value)||!Number.isFinite(amount))return 0;return value*Math.max(-1,Math.min(1,amount));}
 function clone(g){return JSON.parse(JSON.stringify(g));}
 const api={TYPES,ORIGINAL_COUNTS,emptyGraph,validate,addInstance,connect,disconnect,originalInventory,fanOut,attenuate,clone};
 if(typeof module!=='undefined'&&module.exports)module.exports=api;root.M55MODULEGRAPH=api;
})(typeof globalThis!=='undefined'?globalThis:this);
