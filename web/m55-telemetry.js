(() => {
'use strict';
if (window.__M55_TELEMETRY__) return;
const CONSENT='m55.diag.telemetry.consent.v1', QUEUE='m55.diag.telemetry.queue.v1', SESSION='m55.diag.telemetry.session.v1';
const relay=String(window.M55_DIAG_RELAY_URL||'').trim(), diag=window.__M55_DIAG__, PERIOD=60000, MAXQ=5;
let timer=null,busy=false,toggle=null,status=null,consentEpoch=0,memoryQueue=[],consentOverride=null;const activeControllers=new Set();
const consent=()=>{if(consentOverride!==null)return consentOverride;try{if(sessionStorage.getItem(CONSENT)==='no')return false}catch(_){}try{return localStorage.getItem(CONSENT)==='yes'}catch(_){return false}};
const setConsent=v=>{consentOverride=!!v;try{v?localStorage.setItem(CONSENT,'yes'):localStorage.removeItem(CONSENT);if(v)sessionStorage.removeItem(CONSENT)}catch(_){try{sessionStorage.setItem(CONSENT,v?'yes':'no')}catch(__){}}};
const sessionId=(()=>{try{let x=sessionStorage.getItem(SESSION);if(!x){x=crypto.randomUUID?crypto.randomUUID():'m55-'+Date.now().toString(36)+'-'+Math.random().toString(36).slice(2);sessionStorage.setItem(SESSION,x)}return x}catch(_){return 'm55-'+Date.now().toString(36)+'-'+Math.random().toString(36).slice(2)}})();
function platform(){const u=navigator.userAgent||'',ios=/iPhone|iPad|iPod/i.test(u)||(navigator.platform==='MacIntel'&&navigator.maxTouchPoints>1),android=/Android/i.test(u);
return {os:ios?'iOS/iPadOS':android?'Android':/Windows/i.test(u)?'Windows':/Macintosh|Mac OS X/i.test(u)?'macOS':/Linux/i.test(u)?'Linux':'Other',
browser:/CriOS/i.test(u)?'Chrome':/EdgiOS|EdgA?/i.test(u)?'Edge':/FxiOS|Firefox/i.test(u)?'Firefox':/OPR|Opera/i.test(u)?'Opera':/Safari/i.test(u)&&!/Chrome|CriOS|Chromium/i.test(u)?'Safari':/Chrome|Chromium/i.test(u)?'Chrome/Chromium':'Other',
engine:ios?'WebKit':/AppleWebKit/i.test(u)&&/Chrome|Chromium|Edg|OPR/i.test(u)?'Blink':/Gecko\//i.test(u)?'Gecko':/AppleWebKit/i.test(u)?'WebKit':'Other',mobile:ios||android};}
function eventSummary(events){return (events||[]).slice(-60).map(e=>({t:Number(e.t)||0,ts:e.ts,cat:String(e.cat||'').slice(0,20),name:String(e.name||'').slice(0,64),
data:e.data&&typeof e.data==='object'?{event:e.data.event&&typeof e.data.event==='object'?{type:e.data.event.type,on:e.data.event.on,note:e.data.event.note,vel:e.data.event.vel,ch:e.data.event.ch,name:e.data.event.name,delta:e.data.event.delta,raw:e.data.event.raw,e:e.data.event.e,value:e.data.event.value}:undefined,
bytes:Array.isArray(e.data.bytes)?e.data.bytes.slice(0,16).map(n=>Number(n)&255):undefined,hex:typeof e.data.hex==='string'?e.data.hex.slice(0,64):typeof e.data.bytes==='string'?e.data.bytes.slice(0,64):undefined,
state:typeof e.data.state==='string'?e.data.state.slice(0,24):undefined,reason:typeof e.data.reason==='string'?e.data.reason.slice(0,80):undefined,
error:typeof e.data.error==='string'?e.data.error.slice(0,120):undefined,sentPorts:Number.isFinite(e.data.sentPorts)?e.data.sentPorts:undefined,autoSelected:typeof e.data.autoSelected==='boolean'?e.data.autoSelected:undefined,inputCount:Number.isFinite(e.data.inputCount)?e.data.inputCount:undefined,outputCount:Number.isFinite(e.data.outputCount)?e.data.outputCount:undefined}:undefined}));}
function payload(reason){const r=diag?JSON.parse(diag.getReport('automatic telemetry')):{},c=r.caps||{},m=r.midi||{},l=window.FM1LINK&&window.FM1LINK.state;
return {schema:'m55-pocket-diagnostic-v1',sessionId,timestamp:new Date().toISOString(),reason,platformInfo:platform(),
runtime:{secureContext:!!c.secureContext,requestMIDIAccess:!!c.hasRequestMIDIAccess,midiState:String(m.state||'unknown'),
webUSB:!!c.hasWebUSB,webBluetooth:!!c.hasWebBluetooth,audioContext:!!c.hasAudioContext,audioWorklet:!!c.hasAudioWorklet,
visibility:String(c.visibility||document.visibilityState||'unknown'),online:navigator.onLine!==false},
fm1:{profile:l&&l.cfg&&['stock','remotefm1'].includes(l.cfg.profile)?l.cfg.profile:'unknown',
inputSelected:!!(l&&l.cfg&&l.cfg.inputId),outputSelected:!!(l&&l.cfg&&l.cfg.outputId),inputCount:Array.isArray(m.inputs)?m.inputs.length:0,outputCount:Array.isArray(m.outputs)?m.outputs.length:0},
audio:{state:r.audio&&r.audio.lastState||null,sampleRate:r.audio&&r.audio.sampleRate||null,workletNode:!!(r.audio&&r.audio.workletNode)},
counts:r.counts||{},recentEvents:eventSummary(r.recentEvents)};}
function queueRead(){try{const q=JSON.parse(localStorage.getItem(QUEUE)||'[]');if(Array.isArray(q)){if(q.length)memoryQueue=q.slice(-MAXQ);return (q.length?q:memoryQueue).slice(-MAXQ)}}catch(_){}return memoryQueue.slice(-MAXQ)}
function queueWrite(q){memoryQueue=q.slice(-MAXQ);try{localStorage.setItem(QUEUE,JSON.stringify(memoryQueue))}catch(_){}}
function enqueue(p){const q=queueRead();q.push(p);queueWrite(q)}
function permanentFailure(status){return status>=400&&status<500&&status!==408&&status!==409&&status!==425&&status!==429}
async function post(p,epoch){if(!relay||!/^https:\/\//i.test(relay))throw Object.assign(Error('HTTPS relay not configured'),{permanent:true});
const body=JSON.stringify(p);if(body.length>60000)throw Object.assign(Error('payload too large'),{permanent:true});
const controller=new AbortController();activeControllers.add(controller);
try{const r=await fetch(relay,{method:'POST',mode:'cors',credentials:'omit',cache:'no-store',keepalive:true,signal:controller.signal,headers:{'Content-Type':'text/plain;charset=UTF-8'},body});
if(epoch!==consentEpoch||!consent())throw Object.assign(Error('consent revoked'),{revoked:true});
if(!r.ok)throw Object.assign(Error('relay HTTP '+r.status),{status:r.status,permanent:permanentFailure(r.status)});
return r.json().catch(()=>({}));}catch(e){if(epoch!==consentEpoch||!consent())throw Object.assign(Error('consent revoked'),{revoked:true});throw e}finally{activeControllers.delete(controller)}}
async function flush(){if(busy||!relay||!navigator.onLine||!consent())return;busy=true;const epoch=consentEpoch;try{const q=queueRead();while(q.length&&epoch===consentEpoch&&consent()){try{await post(q[0],epoch);if(epoch!==consentEpoch||!consent())return;q.shift();queueWrite(q)}catch(e){if(e.permanent){q.shift();queueWrite(q);continue}throw e}}}catch(e){if(!e.revoked)setStatus('Upload mislukt; rapport lokaal bewaard')}finally{busy=false}}
function setStatus(s){if(status)status.textContent=s}
async function send(reason){if(!consent()||!relay||!diag)return false;const epoch=consentEpoch;let p;try{p=payload(reason)}catch(_){return false}
try{await post(p,epoch);if(epoch!==consentEpoch||!consent())return false;setStatus('Upload OK · '+new Date().toLocaleTimeString());return true}
catch(e){if(e.permanent){setStatus('Rapport geweigerd door relay (HTTP '+e.status+')');return false}if(!e.revoked&&epoch===consentEpoch&&consent()){enqueue(p);setStatus('Upload mislukt · lokaal bewaard')}return false}}
function revoke(){consentEpoch++;setConsent(false);for(const controller of activeControllers){try{controller.abort()}catch(_){}}activeControllers.clear();memoryQueue=[];try{localStorage.removeItem(QUEUE)}catch(_){}if(timer)clearInterval(timer);timer=null;update();setStatus('Automatische upload uit')}
function update(){if(!toggle)return;const ready=/^https:\/\//i.test(relay);toggle.disabled=!ready;toggle.textContent=!ready?'Auto-upload: relay ontbreekt':consent()?'Auto-upload: AAN':'Auto-upload: UIT';toggle.setAttribute('aria-pressed',String(consent()));
setStatus(!ready?'Relay niet geconfigureerd':consent()?'Toestemming actief':'Upload uitgeschakeld')}
function mount(){const h=document.querySelector('#m55-diag-hdr');if(!h||toggle)return;
toggle=document.createElement('button');toggle.type='button';toggle.id='m55-diag-upload-toggle';toggle.addEventListener('click',async()=>{
if(consent()){revoke();return}
if(!window.confirm('Automatische diagnostische upload inschakelen? Rapporten bevatten apparaat-/browsercategorie, FM-1-profiel, audio/MIDI-status en ontvangen MIDI-eventbytes. Geen GitHub-token, cookies, volledige URL of ruwe apparaat-ID wordt meegestuurd.'))return;
consentEpoch++;setConsent(true);update();await send('consent-start');flush();if(!timer)timer=setInterval(()=>{if(document.visibilityState==='visible')send('periodic').then(flush)},PERIOD)});
status=document.createElement('span');status.id='m55-diag-upload-status';status.setAttribute('aria-live','polite');h.append(toggle,status);update();
if(consent()&&relay&&!timer){timer=setInterval(()=>{if(document.visibilityState==='visible')send('periodic').then(flush)},PERIOD);send('resume').then(flush)}}
function boot(){mount();new MutationObserver(mount).observe(document.documentElement,{childList:true,subtree:true});
window.addEventListener('online',flush);document.addEventListener('visibilitychange',()=>{if(document.visibilityState==='visible')flush();else if(consent())send('visibility-hidden')});
window.addEventListener('pagehide',()=>{if(consent())send('pagehide')});
window.__M55_TELEMETRY__={enabled:consent,send:r=>send(r||'manual'),flush,sessionId,relayConfigured:!!relay,revoke,queueRead};}
if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',boot,{once:true});else boot();
})();