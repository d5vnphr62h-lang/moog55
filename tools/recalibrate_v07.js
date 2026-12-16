// Eenmalig: herijkt cutoff/res van de patches na de filterkalibratie D5 (zie docs/SYSTEM55_FIDELITY.md).
// HISTORICAL met bronvermelding "frequency/Q maximum": waarde blijft (nu echt open / zelfoscillerend, zoals de bron zegt).
// Overig: behoud de toon van v0.6 = nieuwe cutoff := echte -12 dB-hoek van het oude filter; res := zelfde terugkoppeling k.
const fs = require('fs'), path = require('path'); const M = require('../web/m55-worklet.js'); const FS = 48000;
const flat = { poly: false, cables: [], attack: 0.0005, decay: 0.001, sustain: 1, release: 0.01, vcaExp: false, vcaGain: 1, master: 1, res: 0, mix: [1, 0, 0], wave: [0, 0, 0] };
function gain(fc, f, cal) { const e = new M.Engine(FS); e.cal = cal; e.setPatch(Object.assign(M.defaultPatch(), flat, { cutoff: fc, baseHz: [f, f, f] })); e.noteOn(69, 127); const o = new Float32Array(9600); e.render(o, 9600); const a = new Float32Array(12000); e.render(a, 12000); let t = 0; for (const x of a) t += x * x; return Math.sqrt(t / a.length); }
function oldCorner(fc) { const ref = gain(fc, 40, false); let lo = 20, hi = 18000; for (let i = 0; i < 24; i++) { const m = Math.sqrt(lo * hi); (20 * Math.log10(gain(fc, m, false) / ref) > -12.04) ? lo = m : hi = m; } return Math.sqrt(lo * hi); }
const dir = path.join(__dirname, '..', 'patches'); const report = [];
for (const f of fs.readdirSync(dir).filter(x => x.endsWith('.json')).sort()) {
  const p = JSON.parse(fs.readFileSync(path.join(dir, f), 'utf8')), st = (p.origin.stated || []).join(' | '), pr = p.params;
  const keep = p.origin.status === 'HISTORICAL' && /frequency maximum|Q (control )?(at maximum|80)/i.test(st);
  const before = { cutoff: pr.cutoff, res: pr.res };
  if (!keep) { pr.cutoff = Math.round(Math.min(18000, Math.max(20, oldCorner(pr.cutoff)))); pr.res = Math.round(Math.min(0.96, pr.res * 3.85 / 4.5) * 100) / 100;
    (p.origin.reconstructed = p.origin.reconstructed || []).push(`v0.7: cutoff ${before.cutoff} Hz -> ${pr.cutoff} Hz en res ${before.res} -> ${pr.res} behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd`); }
  else (p.origin.reconstructed = p.origin.reconstructed || []).push('v0.7: cutoff/res ongewijzigd; volgens de bron (frequentie/Q maximaal) staat het filter nu echt open resp. bij zelfoscillatie');
  fs.writeFileSync(path.join(dir, f), JSON.stringify(p, null, 2) + '\n'); report.push(`${f.padEnd(26)} ${keep ? 'KEEP' : 'ADJ '}  cutoff ${before.cutoff} -> ${pr.cutoff}   res ${before.res} -> ${pr.res}`);
}
console.log(report.join('\n'));
