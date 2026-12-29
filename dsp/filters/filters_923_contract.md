# 923 — Filters (Contract Draft)

1. Functie
Passieve eerste-orde laagdoorlaat- (6 dB/oct) en hoogdoorlaatsectie (6 dB/oct)
met discrete RC-benadering:
  alpha = exp(-2 * pi * f_c / f_s)
  y_lp  = (1 - alpha) * x + alpha * y_lp_prev
  y_hp  = x - y_lp (gebaseerd op afzonderlijke hp_state)

2. Domein- en foutcontract
- f_s <= 0 of niet-eindig  -> invalid_sample_rate
- f_c niet in (0, f_s / 2) -> invalid_cutoff
- x niet-eindig            -> invalid_input
