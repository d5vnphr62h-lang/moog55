/* M55 module graph runtime — first executable DSP slice.
 * MPL-2.0. This is a deliberately bounded graph interpreter, not yet a full
 * System 55 simulator and not yet wired into the production AudioWorklet.
 * Supported types: 921/921B, 911, 995 (CV only), 902, 904A, 994, CP3A.
 * Cyclic graphs and unsupported modules fail explicitly; no cable is silently dropped.
 */
'use strict';
(function(root){
 const G=typeof module!=='undefined'&&module.exports?require('./module-graph.js'):root.M55MODULEGRAPH;
 const SUPPORTED=new Set(['921','921B','911','995','902','904A','994','CP3A']);
 function compile(graph){
  const errors=G.validate(graph);
  if(errors.length)throw Error('invalid graph: '+errors.join('; '));
  for(const n of graph.instances)if(!SUPPORTED.has(n.type))throw Error('DSP module not implemented: '+n.type+' ('+n.id+')');
  const indegree=new Map(graph.instances.map(n=>[n.id,0])), outgoing=new Map(graph.instances.map(n=>[n.id,[]]));
  for(const e of graph.edges){indegree.set(e.to.instance,indegree.get(e.to.instance)+1);outgoing.get(e.from.instance).push(e);}
  const queue=graph.instances.filter(n=>indegree.get(n.id)===0).map(n=>n.id), order=[];
  while(queue.length){const id=queue.shift();order.push(id);for(const e of outgoing.get(id)){const d=e.to.instance;indegree.set(d,indegree.get(d)-1);if(indegree.get(d)===0)queue.push(d);}}
  if(order.length!==graph.instances.length)throw Error('DSP graph contains a cycle; feedback routing is not implemented in this runtime');
  return {schema:graph.schema, nodes:graph.instances.map(n=>({...n,params:{...n.params}})), edges:graph.edges.map(e=>({...e,from:{...e.from},to:{...e.to}})), order};
 }
 function createState(compiled,sampleRate=48000){
  if(!(sampleRate>0&&Number.isFinite(sampleRate)))throw Error('sampleRate must be positive');
  const nodes={};for(const n of compiled.nodes)nodes[n.id]={phase:0,env:0,stage:'idle',filter:0,gate:false};
  return {sampleRate,nodes,frame:0};
 }
 function clamp(x,a,b){return Math.max(a,Math.min(b,x));}
 function portValue(values,id,port){return values[id]&&values[id][port]!==undefined?values[id][port]:0;}
 function renderSample(compiled,state,controls={}){
  const values={};
  for(const id of compiled.order){
   const n=compiled.nodes.find(x=>x.id===id),p=n.params||{},s=state.nodes[id],incoming=compiled.edges.filter(e=>e.to.instance===id);
   const get=(port)=>incoming.filter(e=>e.to.port===port).reduce((sum,e)=>sum+portValue(values,e.from.instance,e.from.port)*e.amount,0);
   const out={};
   if(n.type==='921'||n.type==='921B'){
    const hz=clamp(Number(p.frequencyHz)||Number(controls.frequencyHz)||220,0.01,state.sampleRate*0.45);
    const phase=s.phase;s.phase=(phase+hz/state.sampleRate)%1;
    const wave=(name)=>name==='sine'?Math.sin(2*Math.PI*phase):name==='triangle'?1-4*Math.abs(phase-.5):name==='rect'?(phase<(Number(p.pulseWidth)||.5)?1:-1):2*phase-1;
    out.sine=wave('sine');out.triangle=wave('triangle');out.saw=wave('saw');out.rect=wave('rect');out.out=wave(p.wave||'saw');
   }else if(n.type==='911'){
    const gate=!!(controls.gates&&controls.gates[id]);if(gate&&!s.gate)s.stage='attack';if(!gate&&s.gate)s.stage='release';s.gate=gate;
    const attack=Math.max(0.001,Number(p.t1??p.attack??.01)),decay=Math.max(.001,Number(p.t2??p.decay??.25)),sustain=clamp(Number(p.esus??p.sustain??.7),0,1),release=Math.max(.001,Number(p.t3??p.release??.3)),dt=1/state.sampleRate;
    if(s.stage==='attack'){s.env=Math.min(1,s.env+dt/attack);if(s.env>=1)s.stage='decay';}
    else if(s.stage==='decay'){s.env=Math.max(sustain,s.env-dt*(1-sustain)/decay);if(s.env<=sustain)s.stage=gate?'sustain':'release';}
    else if(s.stage==='sustain'){s.env=sustain;if(!gate)s.stage='release';}
    else if(s.stage==='release'){s.env=Math.max(0,s.env-dt*Math.max(s.env,.0001)/release);if(s.env<=.0001){s.env=0;s.stage='idle';}}
    out.out=s.env;
   }else if(n.type==='995'){
    out.out=get('in')*clamp(Number(p.amount??1),-1,1);
   }else if(n.type==='994'){
    const v=get('in1')+get('in2');for(const key of ['out1a','out1b','out2a','out2b'])out[key]=v;
   }else if(n.type==='902'){
    const audio=get('in'),hasGain=incoming.some(e=>e.to.port==='gain'),cv=hasGain?clamp(get('gain'),0,1):clamp(Number(p.gain??1),0,1);out.out=audio*cv;
   }else if(n.type==='904A'){
    const x=get('in'),cv=get('cutoff'),cutoff=clamp(Number(p.cutoffHz??1800)*Math.pow(2,cv*4),20,state.sampleRate*.45);
    const a=1-Math.exp(-2*Math.PI*cutoff/state.sampleRate);s.filter+=a*(x-s.filter);out.out=s.filter;
   }else if(n.type==='CP3A'){
    out.out=incoming.filter(e=>e.signal==='AUDIO').reduce((sum,e)=>sum+portValue(values,e.from.instance,e.from.port)*e.amount,0);
   }
   values[id]=out;
  }
  state.frame++;return values;
 }
 function renderBlock(compiled,state,frames,controls={}){
  const out=new Float32Array(frames);for(let i=0;i<frames;i++){const v=renderSample(compiled,state,controls);out[i]=v[controls.outputInstance]?.[controls.outputPort||'out']||0;}return out;
 }
 const api={SUPPORTED,compile,createState,renderSample,renderBlock};
 if(typeof module!=='undefined'&&module.exports)module.exports=api;root.M55GRAPHDSP=api;
})(typeof globalThis!=='undefined'?globalThis:this);
