# 907A — Fixed Filter Bank (Contract Draft)

1. Functie
Acht vaste bandfilters (nominaal: 350, 500, 700, 1000, 1400, 2000, 2800, 4000 Hz)
plus een laagdoorlaatband (250 Hz) en hoogdoorlaatband (5600 Hz). Per band is een
genormaliseerde versterking g_k in [0.0, 1.0] instelbaar.

2. Domein- en foutcontract
- f_s <= 0 of niet-eindig -> invalid_sample_rate
- gain buiten [0.0, 1.0]  -> invalid_parameter
- bandindex niet in 0..9  -> invalid_band
- x niet-eindig           -> invalid_input
