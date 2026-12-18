const cors=env=>({'Access-Control-Allow-Origin':env.ALLOWED_ORIGIN,'Access-Control-Allow-Methods':'POST, OPTIONS','Access-Control-Allow-Headers':'Content-Type','Access-Control-Max-Age':'86400','Vary':'Origin'});
const reply=(o,s,e)=>new Response(JSON.stringify(o),{status:s,headers:{...cors(e),'Content-Type':'application/json','Cache-Control':'no-store'}});
function sanitize(p){
if(!p||p.schema!=='m55-pocket-diagnostic-v1'||!/^[a-zA-Z0-9-]{8,80}$/.test(String(p.sessionId||'')))throw Error('invalid payload');
const d=new Date(p.timestamp);if(!Number.isFinite(d.getTime()))throw Error('invalid timestamp');
const pi=p.platformInfo||{},r=p.runtime||{},f=p.fm1||{},a=p.audio||{},o={schema:p.schema,sessionId:String(p.sessionId),timestamp:d.toISOString(),reason:String(p.reason||'periodic').slice(0,24),
platformInfo:{os:String(pi.os||'Other').slice(0,24),browser:String(pi.browser||'Other').slice(0,24),engine:String(pi.engine||'Other').slice(0,24),mobile:!!pi.mobile},
runtime:{secureContext:!!r.secureContext,requestMIDIAccess:!!r.requestMIDIAccess,midiState:String(r.midiState||'unknown').slice(0,48),webUSB:!!r.webUSB,webBluetooth:!!r.webBluetooth,audioContext:!!r.audioContext,audioWorklet:!!r.audioWorklet,visibility:String(r.visibility||'unknown').slice(0,20),online:!!r.online},
fm1:{profile:['stock','remotefm1'].includes(f.profile)?f.profile:'unknown',inputSelected:!!f.inputSelected,outputSelected:!!f.outputSelected,inputCount:Math.min(64,Number(f.inputCount)||0),outputCount:Math.min(64,Number(f.outputCount)||0)},
audio:{state:String(a.state||'unknown').slice(0,20),sampleRate:Number(a.sampleRate)||null,workletNode:!!a.workletNode},counts:{},recentEvents:[]};
for(const k of ['total','errors','midiIn','midiOut','audio','lifecycle'])o.counts[k]=Math.min(1000000,Math.max(0,Number(p.counts&&p.counts[k])||0));
if(Array.isArray(p.recentEvents))o.recentEvents=p.recentEvents.slice(-60).map(e=>({t:Number(e.t)||0,ts:String(e.ts||'').slice(0,32),cat:String(e.cat||'').slice(0,20),name:String(e.name||'').slice(0,64),
data:e.data&&typeof e.data==='object'?{event:e.data.event&&typeof e.data.event==='object'?{type:String(e.data.event.type||'').slice(0,16),on:e.data.event.on,note:e.data.event.note,vel:e.data.event.vel,ch:e.data.event.ch,name:typeof e.data.event.name==='string'?e.data.event.name.slice(0,24):undefined,delta:Number.isFinite(e.data.event.delta)?e.data.event.delta:undefined,raw:Number.isFinite(e.data.event.raw)?e.data.event.raw:undefined,e:Number.isInteger(e.data.event.e)?e.data.event.e:undefined,value:Number.isFinite(e.data.event.value)?e.data.event.value:undefined}:undefined,
bytes:Array.isArray(e.data.bytes)?e.data.bytes.slice(0,16).map(x=>Number(x)&255):undefined,hex:typeof e.data.hex==='string'?e.data.hex.slice(0,64):undefined,
state:typeof e.data.state==='string'?e.data.state.slice(0,24):undefined,reason:typeof e.data.reason==='string'?e.data.reason.slice(0,80):undefined,
error:typeof e.data.error==='string'?e.data.error.slice(0,120):undefined,sentPorts:e.data.sentPorts,autoSelected:typeof e.data.autoSelected==='boolean'?e.data.autoSelected:undefined,inputCount:Number.isFinite(e.data.inputCount)?e.data.inputCount:undefined,outputCount:Number.isFinite(e.data.outputCount)?e.data.outputCount:undefined}:undefined}));return o;}
export default {async fetch(req,env){
const origin=req.headers.get('Origin')||'';if(!env.ALLOWED_ORIGIN||origin!==env.ALLOWED_ORIGIN)return new Response('origin denied',{status:403});
if(req.method==='OPTIONS')return new Response(null,{status:204,headers:cors(env)});
if(req.method!=='POST')return reply({error:'method not allowed'},405,env);
if(!env.GITHUB_TOKEN||!env.GITHUB_REPO)return reply({error:'relay not configured'},503,env);
if(Number(req.headers.get('Content-Length')||0)>60000)return reply({error:'payload too large'},413,env);
try{const raw=await req.text();if(raw.length>60000)return reply({error:'payload too large'},413,env);const p=sanitize(JSON.parse(raw));
const day=p.timestamp.slice(0,10),file=p.timestamp.replace(/[:.]/g,'-')+'-'+crypto.randomUUID()+'.json',path='sessions/'+day+'/'+p.sessionId+'/'+file;
const bytes=new TextEncoder().encode(JSON.stringify(p,null,2));let binary='';for(let i=0;i<bytes.length;i+=0x8000)binary+=String.fromCharCode(...bytes.subarray(i,i+0x8000));const content=btoa(binary);
const gh=await fetch('https://api.github.com/repos/'+env.GITHUB_REPO+'/contents/'+path,{method:'PUT',headers:{Authorization:'Bearer '+env.GITHUB_TOKEN,Accept:'application/vnd.github+json','X-GitHub-Api-Version':'2022-11-28','User-Agent':'M55-Pocket-Diagnostics-Relay','Content-Type':'application/json'},body:JSON.stringify({message:'diagnostics: '+day+' '+p.platformInfo.os+'/'+p.platformInfo.browser,content})});
if(!gh.ok)return reply({error:'storage rejected',status:gh.status},502,env);return reply({ok:true,stored:true,path},201,env);
}catch(e){return reply({error:String(e&&e.message||e).slice(0,120)},400,env)}}};