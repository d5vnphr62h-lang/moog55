# Eerste uitvoerbare System 55-modulegraph-slice

Status: experimentele, host-side DSP-proef. Niet gekoppeld aan de productie-AudioWorklet en niet geschikt verklaard voor realtime- of FM-1-firmwaregebruik.

## Wat deze slice doet

`web/module-graph-runtime.js` compileert een geldige, acyclische modulegraph naar een topologische uitvoervolgorde. De eerste ondersteunde DSP-types zijn:
- 921 en 921B: afzonderlijke sine-, triangle-, saw- en rectangle-uitgangen.
- 911: onafhankelijke envelope-state per module-instance, met T1/T2/Esus/T3-parameters (legacy ADSR-aliassen blijven voor de proef beschikbaar).
- 995: CV-attenuatie met positieve of negatieve hoeveelheid.
- 902: audio-input vermenigvuldigd met een CV-gain-input.
- 904A: eenvoudige éénpolige low-pass als eerste hoorbare placeholder, niet het historische 4-pole circuit.
- 994: twee geïsoleerde multiple-banken (in1 → out1a/out1b; in2 → out2a/out2b).
- CP3A: eenvoudige audiosom.

De 921/921B graph-definities bieden nu aparte waveform-poorten. De oude generieke `out`-poort blijft voor schema-compatibiliteit bestaan.

## Wat deze slice nadrukkelijk nog niet doet

- Geen integratie in `web/m55-worklet.js` of `web/ui.js`; de bestaande browser-engine blijft de huidige vaste DSP-route gebruiken.
- Geen C-engine graph compiler en geen FM-1 firmware.
- Geen feedback/cyclische graph-routes; die worden expliciet geweigerd, niet stil verwijderd.
- Niet-ondersteunde modules worden expliciet geweigerd bij compile, terwijl hun data in de graph blijft staan.
- De huidige interpreter maakt tijdelijke JS-objecten en zoekt verbindingen tijdens sample-rendering. Dit is functioneel testmateriaal, geen realtime-veilige audio-callback.
- 911/904A/902-modellen zijn eerste digitale benaderingen; geen circuit-level reconstructies.

## Tests

`tests/module-graph-runtime.test.js` controleert topologische compilatie, echte sampleverandering door een 911 → 995 → 902-modulatieroute, effect van attenuator-diepte, verwijderen van een audiokabel, expliciete weigering van niet-ondersteunde modules en cyclische verbindingen.

De runtime wordt ook opgenomen in `tests/run_all.sh` en de RemoteFM1 GitHub Actions-workflow. De tests bewijzen alleen de host-side gedragsslice, niet de klankfideliteit of realtimegeschiktheid.

## Volgende technische stap

Vóór productie-integratie moet de compiler een immutable execution plan met vooraf gealloceerde per-instance DSP-state genereren. De audio callback mag geen objecten/arrays alloceren, lineair door alle nodes zoeken of graph-validatie uitvoeren. Daarna kan de runtime als afzonderlijke graph-renderer achter een gecontroleerde AudioWorklet-graph-swap worden geïntegreerd, met behoud van de legacy engine en alle 13 patches.
