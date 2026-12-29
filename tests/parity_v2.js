const M=require('../web/m55-worklet.js'); const fs=require('fs');
const BUILD_DIR=process.env.M55_TEST_BUILD_DIR || 'build';
const {SRC,DST,SIG,WAVE,NOISE}=M;
function run(sc){ const e=new M.Engine(48000); e.cal=(process.argv[2]==="1"); const p=M.defaultPatch(); p.poly=false;
 if(sc==1){ p.cables=[{src:SRC.EG1,dst:DST.VCF_CUT,type:SIG.CV,amount:.45,enabled:true},{src:SRC.LFO,dst:DST.VCA,type:SIG.CV,amount:.3,enabled:true},{src:SRC.VCO1,dst:DST.LFO_RATE,type:SIG.CV,amount:.5,enabled:true}]; p.wave[0]=WAVE.RECT; p.pw[0]=.3; p.res=.7; }
 if(sc==2){ p.wave[1]=WAVE.SAW; p.noise=NOISE.PINK; p.fmIndex[0]=1; p.cables=[{src:SRC.VCO2,dst:DST.VCO1_FM,type:SIG.AUDIO,amount:.8,enabled:true},{src:SRC.NOISE,dst:DST.VCF_CUT,type:SIG.AUDIO,amount:.2,enabled:true}]; }
 e.setPatch(p); e.noteOn(60,100); const out=new Float32Array(12000); e.render(out,6000,0); e.noteOff(60); e.render(out,6000,6000); return out; }
let allok=true;
for(const sc of [0,1,2]){ const c=fs.readFileSync(`${BUILD_DIR}/c2_${process.argv[2]}_${sc}.txt`,'utf8').trim().split('\n').map(Number); const j=run(sc);
 let maxd=0,sq=0,sig=0,first=-1; for(let i=0;i<c.length;i++){const d=Math.abs(c[i]-j[i]); if(d>maxd){maxd=d;} if(d>1e-3&&first<0)first=i; sq+=d*d; sig+=c[i]*c[i];}
 const rms=Math.sqrt(sq/c.length), srms=Math.sqrt(sig/c.length);
 console.log(`scenario ${sc}: n=${c.length} maxAbsDiff=${maxd.toExponential(2)} rmsDiff=${rms.toExponential(2)} signalRMS=${srms.toFixed(4)} firstDiff>1e-3 @ ${first}`);
 if(!(maxd<5e-3)) allok=false; }
console.log(allok?'PARITY OK (<5e-3 abs)':'PARITY MISMATCH'); process.exit(allok?0:1);
