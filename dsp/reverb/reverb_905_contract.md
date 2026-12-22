# 905 — Reverberation Unit (Contract Draft)

1. Functie
Eenvoudige vertragingslijn met terugkoppeling en dry/wet-mix als geïsoleerd
referentiemodel voor de 905-veergalm:
  wet = buf[idx]
  buf[idx] = x + feedback * wet
  y = (1 - mix) * x + mix * wet
