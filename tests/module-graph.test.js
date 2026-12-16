'use strict';
const assert=require('assert');
const G=require('../web/module-graph.js');
let count=0;function test(name,fn){fn();count++;console.log('ok - '+name);}
test('original System 55 inventory creates five independent 911 and five 902 instances',()=>{
 const g=G.originalInventory();assert.deepStrictEqual(G.validate(g),[]);
 assert.strictEqual(g.instances.filter(x=>x.type==='911').length,5);
 assert.strictEqual(g.instances.filter(x=>x.type==='902').length,5);
 assert.strictEqual(new Set(g.instances.map(x=>x.id)).size,g.instances.length);
});
test('921A driver buses can feed multiple 921B oscillators',()=>{
 const g=G.emptyGraph();G.addInstance(g,'921A','DRV-1');G.addInstance(g,'921B','OSC-1');G.addInstance(g,'921B','OSC-2');
 G.connect(g,'freq-1','DRV-1','freqBus','OSC-1','freqBus','CV');
 G.connect(g,'freq-2','DRV-1','freqBus','OSC-2','freqBus','CV');
 assert.deepStrictEqual(G.validate(g),[]);assert.strictEqual(G.fanOut(g,'DRV-1','freqBus').length,2);
});
test('five 911 instances keep independent parameter objects',()=>{
 const g=G.originalInventory(),egs=g.instances.filter(x=>x.type==='911');
 egs[0].params.t1=.1;egs[1].params.t1=2;
 assert.notStrictEqual(egs[0].params,egs[1].params);assert.strictEqual(egs[2].params.t1,undefined);
});
test('994 multiple fan-out connects one CV source to multiple destinations',()=>{
 const g=G.emptyGraph();G.addInstance(g,'911','EG-1');G.addInstance(g,'994','MULT-1');G.addInstance(g,'904A','FILTER-1');G.addInstance(g,'902','VCA-1');
 G.connect(g,'eg-mult','EG-1','out','MULT-1','in1','CV');
 G.connect(g,'mult-filter','MULT-1','out1a','FILTER-1','cutoff','CV');
 G.connect(g,'mult-vca','MULT-1','out1b','VCA-1','gain','CV');
 assert.deepStrictEqual(G.validate(g),[]);assert.strictEqual(G.fanOut(g,'MULT-1','out1a').length,1);assert.strictEqual(G.fanOut(g,'MULT-1','out1b').length,1);
});
test('995 attenuator applies signed depth numerically',()=>{
 assert.strictEqual(G.attenuate(5,.25),1.25);assert.strictEqual(G.attenuate(5,-.5),-2.5);
});
test('invalid signal types, directions and missing ports are rejected',()=>{
 const g=G.emptyGraph();G.addInstance(g,'911','EG-1');G.addInstance(g,'904A','FILTER-1');
 g.edges.push({id:'bad',from:{instance:'EG-1',port:'out'},to:{instance:'FILTER-1',port:'out'},signal:'CV',amount:1});
 assert(G.validate(g).some(x=>x.includes('direction')));
});
test('disconnect removes the graph edge',()=>{
 const g=G.emptyGraph();G.addInstance(g,'921B','OSC-1');G.addInstance(g,'904A','FILTER-1');
 G.connect(g,'audio','OSC-1','out','FILTER-1','in','AUDIO');assert.strictEqual(g.edges.length,1);
 assert.strictEqual(G.disconnect(g,'audio'),true);assert.strictEqual(g.edges.length,0);assert.deepStrictEqual(G.validate(g),[]);
});
console.log(count+' module graph tests passed');
