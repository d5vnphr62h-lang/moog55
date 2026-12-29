# 904C — Filter Coupler (Contract Draft)

1. Functie
De 904C koppelt een 904A (LP) en 904B (HP) in twee modi:
- `bandpass`: serieschakeling -> uitgang = y_hp (waarbij HP gevoed wordt door LP)
- `bandreject`: parallelschakeling -> uitgang = 0.5 * (y_lp + y_hp)

2. Domein- en foutcontract
- `mode` niet in {bandpass, bandreject} -> invalid_mode
- y_lp of y_hp niet-eindig             -> invalid_input
- berekende uitgang niet-eindig        -> numeric_overflow
