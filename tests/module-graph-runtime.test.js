'use strict';
const assert=require('assert');
const G=require('../web/module-graph.js');
const R=require('../web/module-graph-runtime.js');
let count=0;function test(name,fn){fn();count++;console.log('ok - '+name);}
function make(amount){
 const g=G.emptyGraph();
 G.addInstance(g,'921B','VCO',{frequencyHz:220,wave:'saw'});
 G.addInstance(g,'911','EG',{attack:.01,decay:.2,sustain:.8,release:.3});
 G.addInstance(g,'995','ATT',{amount});
 G.addInstance(g,'902','VCA',{gain:1});
 G.connect(g,'osc-vca','VCO','saw','VCA','in','AUDIO');
 G.connect(g,'eg-att','EG','out','ATT','in','CV');
 G.connect(g,'att-vca','ATT','out','VCA','gain','CV');
 return g;
}
test('compiler preserves independent instances and creates deterministic topological order',()=>{
 const g=make(.5),c=R.compile(g);assert.strictEqual(c.nodes.length,4);assert.deepStrictEqual(c.order,['VCO','EG','ATT','VCA']);
});
test('a connected 911 to 995 to 902 path changes rendered audio',()=>{
 const g=make(.5),c=R.compile(g),s=R.createState(c,48000);
 const a=R.renderBlock(c,s,256,{gates:{EG:true},outputInstance:'VCA'});
 const peak=a.reduce((m,x)=>Math.max(m,Math.abs(x)),0);
 assert(peak>0.001,'expected audible nonzero output, peak='+peak);
});
test('changing 995 attenuation changes actual rendered sample amplitude',()=>{
 function peak(amount){const c=R.compile(make(amount)),s=R.createState(c,48000);const b=R.renderBlock(c,s,512,{gates:{EG:true},outputInstance:'VCA'});return b.reduce((m,x)=>Math.max(m,Math.abs(x)),0);}
 const low=peak(.2),high=peak(.8);assert(high>low*2.5,'attenuator must affect samples: '+low+' vs '+high);
});
test('disconnecting the VCA audio cable removes the audible path',()=>{
 const g=make(.7);G.disconnect(g,'osc-vca');const c=R.compile(g),s=R.createState(c,48000);
 const b=R.renderBlock(c,s,256,{gates:{EG:true},outputInstance:'VCA'});
 assert.strictEqual(b.reduce((m,x)=>Math.max(m,Math.abs(x)),0),0);
});
test('994 dual multiple banks do not cross-connect',()=>{
 const g=G.emptyGraph();G.addInstance(g,'921B','SAW',{frequencyHz:100,wave:'saw'});G.addInstance(g,'921B','SINE',{frequencyHz:100,wave:'sine'});G.addInstance(g,'994','M');
 G.connect(g,'saw-m','SAW','saw','M','in1','AUDIO');G.connect(g,'sine-m','SINE','sine','M','in2','AUDIO');
 const c=R.compile(g),s=R.createState(c,48000),v=R.renderSample(c,s);
 assert.strictEqual(v.M.out1a,-1);assert(Math.abs(v.M.out2a)<1e-12);
});
test('921B waveform outputs are distinct typed ports',()=>{
 const g=G.emptyGraph();G.addInstance(g,'921B','V');
 for(const p of ['sine','triangle','saw','rect'])assert(G.TYPES['921B'].ports[p]&&G.TYPES['921B'].ports[p].signals.includes('AUDIO'));
});
test('unsupported modules fail explicitly rather than disappearing from the graph',()=>{
 const g=G.emptyGraph();G.addInstance(g,'914','FILTERBANK');assert.throws(()=>R.compile(g),/not implemented: 914/);
});
test('feedback cycles fail explicitly in this initial runtime',()=>{
 const g=G.emptyGraph();G.addInstance(g,'904A','F1');G.addInstance(g,'904A','F2');
 G.connect(g,'a','F1','out','F2','in','AUDIO');G.connect(g,'b','F2','out','F1','in','AUDIO');
 assert.throws(()=>R.compile(g),/contains a cycle/);
});
console.log(count+' module graph DSP runtime tests passed');
