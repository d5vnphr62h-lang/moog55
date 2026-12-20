const M=require('../web/m55-worklet.js'); const fs=require('fs');
const {SRC,DST,SIG,WAVE,NOISE,ENV_MODEL}=M;
function run(sc){ const e=new M.Engine(48000); e.cal=true; const p=M.defaultPatch(); p.poly=false;
 if(sc==3) p.glide=0.1;
 if(sc==4){ p.mix=[1,.5,.25]; p.noiseMix=.5; p.noise=NOISE.PINK; p.lfoWave=1; p.lfoHz=5; p.lfoPitch=.3; p.lfoAmp=.6; }
 if(sc==5){ p.cables=[{src:SRC.EXT1,dst:DST.VCF_CUT,type:SIG.CV,amount:.5,enabled:true},{src:SRC.EXT2,dst:DST.VCO2_1V,type:SIG.CV,amount:.2,enabled:true},{src:SRC.EXT1,dst:DST.LFO_RATE,type:SIG.CV,amount:.5,enabled:true}]; p.lfoWave=3; p.lfoAmp=.4; }
 if(sc==7){ p.wave=[WAVE.SINE,WAVE.SINE,WAVE.SINE]; p.baseHz=[110,165,440]; p.mix=[0,1,0]; p.noiseMix=0;
   p.attack=.001; p.sustain=1; p.release=.05; p.vcaGain=1; p.vcaExp=false; p.master=1; p.cutoff=18000; p.res=0;
   p.cables=[{src:SRC.VCO1,dst:DST.VCO2_SYNC,type:SIG.TRIGGER,amount:1,enabled:true}]; }
 if(sc==6){ p.wave=[WAVE.SAW,WAVE.TRIANGLE,WAVE.SINE]; p.mix=[1,0,0]; p.noiseMix=0;
   p.attack=.005; p.decay=.01; p.sustain=1; p.release=.05; p.cutoff=300; p.res=.2;
   p.vcaGain=1; p.vcaExp=false; p.master=1; p.lfoPitch=0; p.lfoAmp=0;
   p.cables=[{src:SRC.EG1,dst:DST.VCF_CUT,type:SIG.CV,amount:.75,enabled:true}]; }
 if(sc==8){ p.envModel=ENV_MODEL.DUAL_911;
   p.egA={delay:.030,attack:.120,decay:.250,sustain:.25,release:.40};
   p.egB={delay:0,attack:.005,decay:.020,sustain:.80,release:.050};
   p.cables=[{src:SRC.EG1,dst:DST.VCF_CUT,type:SIG.CV,amount:.75,enabled:true},
             {src:SRC.EG2,dst:DST.VCA,type:SIG.CV,amount:.65,enabled:true}]; }
 e.setPatch(p); if(sc==5){ e.setExt(0,.6); e.setExt(1,-.4); }
 const out=new Float32Array(12000); let pos=0; const r=(n)=>{ e.render(out,n,pos); pos+=n; };
 const firstNote=sc==6?55:60;
 e.noteOn(firstNote,100);
 if(sc==8){ r(8000); e.noteOff(60); r(4000); return out; }
 r(3000);
 if(sc==3||sc==5){ e.noteOn(67,110); r(1500); e.setBend(2); r(3500); } else r(5000);
 e.noteOff((sc==4 || sc==7)?60:(sc==6?55:67)); r(4000); return out; }
let allok=true;
for(const sc of [3,4,5,6,7,8]){ const c=fs.readFileSync(`build/c3_${sc}.txt`,'utf8').trim().split('\n').map(Number); const j=run(sc);
 let maxd=0,sq=0,sig=0,first=-1; for(let i=0;i<c.length;i++){const d=Math.abs(c[i]-j[i]); if(d>maxd){maxd=d;} if(d>1e-3&&first<0)first=i; sq+=d*d; sig+=c[i]*c[i];}
 const rms=Math.sqrt(sq/c.length), srms=Math.sqrt(sig/c.length);
 console.log(`scenario ${sc}: n=${c.length} maxAbsDiff=${maxd.toExponential(2)} rmsDiff=${rms.toExponential(2)} signalRMS=${srms.toFixed(4)} firstDiff>1e-3 @ ${first}`);
 let nbad=0; for(let i=0;i<c.length;i++) if(Math.abs(c[i]-j[i])>5e-3) nbad++;
 /* a square LFO edge may fall one sample apart between float (C) and double (JS) phase accumulators: tolerate <=2 such samples when the rms difference stays tiny */
 if(!(maxd<5e-3 || (nbad<=2 && rms<1e-4))) allok=false; if(nbad) console.log('  samples >5e-3:',nbad); }
console.log(allok?'PARITY OK (<5e-3 abs, behalve max 2 randvallen van een blok-LFO, zie commentaar)':'PARITY MISMATCH'); process.exit(allok?0:1);
