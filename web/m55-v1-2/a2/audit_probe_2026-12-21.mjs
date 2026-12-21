import { validatePatchV1_2 as v, M55_V1_2_REGISTRY as R, M55_FM_COUPLINGS as C } from "../m55_v1_2_schema.mjs";
const P=(modules,routes=[],x={})=>({id:"p",name:"p",schemaVersion:1,modules,routes,...x});
const c=(id,s,sp,d,dp,x={})=>({id,routeClass:"PATCH_CABLE",srcMod:s,srcPort:sp,dstMod:d,dstPort:dp,...x});
const out=[];const t=(n,r)=>out.push(`${r.ok?"AKKOORD ":"AFGEWEZEN"} | ${n}${r.errors.length?" -> "+r.errors.join("; "):""}${r.warnings?.length?" [warn: "+r.warnings.join("; ")+"]":""}`);
t("lege patch (0 modules)",v(P([])));
t("patch zonder OUT_BUS",v(P([{id:"v",type:"921B_VCO"}])));
t("module zonder verbindingen naast OUT_BUS",v(P([{id:"o",type:"OUT_BUS"},{id:"v",type:"921B_VCO"}])));
t("module-id '__proto__'",v(P([{id:"__proto__",type:"921B_VCO"}])));
t("module-id met spaties/lang (10k)",v(P([{id:" ".repeat(3)+"x".repeat(100),type:"921B_VCO"}])));
t("patch.id 'x'.repeat(5000) (<16KB)",v({...P([]),id:"x".repeat(5000)}));
t("extra onbekend veld op patch/module/route genegeerd",v({...P([{id:"v",type:"921B_VCO",bogus:1}],[]),zzz:1}));
t("schemaVersion '1' (string)",v({...P([]),schemaVersion:"1"}));
t("params string-waarde",v(P([{id:"e",type:"911_EG",params:{attack:"snel"}}])));
t("params onbekende parameternaam op 911_EG ('cutoff')",v(P([{id:"e",type:"911_EG",params:{cutoff:1}}])));
t("params attack buiten fysieke range (-5, 1e9)",v(P([{id:"e",type:"911_EG",params:{attack:-5,decay:1e9}}])));
t("params geneste object met NaN",v(P([{id:"e",type:"911_EG",params:{a:{b:NaN}}}])));
t("params __proto__ via JSON.parse",v(P([{id:"e",type:"911_EG",params:JSON.parse('{"__proto__":{"x":1},"a":1}')}])));
const E=[{id:"k",type:"951_KBD"},{id:"e",type:"911_EG"},{id:"a",type:"902_VCA"},{id:"v",type:"921B_VCO"},{id:"f",type:"904A_VCF"},{id:"o",type:"OUT_BUS"}];
t("fan-out: één CV-uitgang naar twee ingangen (zonder 994)",v(P(E,[c("r1","e","out_cv","a","in_cv_ctl"),c("r2","e","out_cv","f","in_cv_cutoff",{coupling:"EXPONENTIAL"})])));
t("zelfde route twee keer (zelfde id)",v(P(E,[c("r1","e","out_cv","a","in_cv_ctl"),c("r1","e","out_cv","a","in_cv_ctl")])));
t("zelfde route twee keer (ander id)",v(P(E,[c("r1","e","out_cv","a","in_cv_ctl"),c("r2","e","out_cv","a","in_cv_ctl")])));
t("GATE -> TRIGGER-ingang",v(P(E,[c("r1","k","out_gate","e","in_trigger")])));
t("TRIGGER -> GATE-ingang",v(P(E,[c("r1","k","out_trigger","e","in_gate")])));
t("amount op AUDIO-route (0.5)",v(P(E,[c("r1","v","out_saw","f","in_audio",{amount:0.5})])));
t("amount als string '0.5'",v(P(E,[c("r1","e","out_cv","a","in_cv_ctl",{amount:"0.5"})])));
t("NORMAL_ROUTE zonder verdere info",v(P(E,[{...c("r1","e","out_cv","a","in_cv_ctl"),routeClass:"NORMAL_ROUTE"}])));
t("SWITCH_ROUTE switchId 42 (getal)",v(P(E,[{...c("r1","e","out_cv","a","in_cv_ctl"),routeClass:"SWITCH_ROUTE",switchId:42}])));
t("CV-zelflus (EG->EG kan niet; 951 out_pitch_cv->951?)",v(P([{id:"v",type:"921B_VCO"}],[c("r1","v","out_saw","v","in_audio")])));
t("AUDIO-cyclus via twee modules (mixer->vcf->mixer)",v(P([{id:"m",type:"984_MIXER"},{id:"f",type:"904A_VCF"}],[c("r1","m","out_audio","f","in_audio"),c("r2","f","out_audio","m","in_1")])));
t("route met srcPort 'out_audio' op 951 (bestaat niet)",v(P(E,[c("r1","k","out_audio","o","in_audio")])));
t("modules niet-array",v({id:"p",name:"p",schemaVersion:1,modules:{},routes:[]}));
t("25 modules",v(P(Array.from({length:25},(_,i)=>({id:"m"+i,type:"921B_VCO"})))));
t("65 routes",v(P(E,Array.from({length:65},(_,i)=>c("r"+i,"e","out_cv","a","in_cv_ctl")))));
// registry zelfconsistentie
const SIG=new Set(["AUDIO","CV","GATE","TRIGGER"]),CAP=new Set(["implemented","planned"]),regIssues=[];
for(const [k,m] of Object.entries(R)){
  if(!CAP.has(m.capability))regIssues.push(`${k}: capability ${m.capability}`);
  for(const [pn,p] of Object.entries(m.ports)){
    if(!SIG.has(p.signal))regIssues.push(`${k}.${pn}: signal ${p.signal}`);
    if(p.dir!=="in"&&p.dir!=="out")regIssues.push(`${k}.${pn}: dir`);
    if(p.coupling&&!C.includes(p.coupling))regIssues.push(`${k}.${pn}: coupling`);
    if(p.coupling&&p.dir==="out"&&!["921A_DRV"].includes(k))regIssues.push(`${k}.${pn}: coupling op uitgang`);
    if(m.capability==="planned"&&p.capability==="implemented")regIssues.push(`${k}.${pn}: poort implemented op planned module`);
    if(m.capability==="implemented"&&p.capability==="planned")regIssues.push(`(info) ${k}.${pn}: planned poort op implemented module`);
  }
  if(m.aggregation){const a=m.aggregation;for(const ip of a.inputPorts??[]){if(!m.ports[ip]||m.ports[ip].dir!=="in")regIssues.push(`${k}: aggregation.inputPorts ${ip} ontbreekt/geen ingang`);else if(m.ports[ip].signal!==a.inputSignal)regIssues.push(`${k}: ${ip} signaal != inputSignal`)}}
  if(m.driverFor&&!R[m.driverFor])regIssues.push(`${k}: driverFor ${m.driverFor} bestaat niet`);
}
const frozen=Object.isFrozen(R["921B_VCO"])||Object.isFrozen(R["921B_VCO"].ports);
console.log(out.map(l=>l.length>260?l.slice(0,260)+" ...":l).join("\n"));console.log("\nREGISTRY-CONSISTENTIE:\n"+(regIssues.join("\n")||"geen problemen")+`\nregistry diep bevroren: ${frozen}`);
