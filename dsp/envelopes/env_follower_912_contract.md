# 912 — Envelope Follower (Contract Draft)

1. Kernrelatie
De 912 extraheert een unipolaire stuurspanning uit een audiosignaal via
dubbelzijdige gelijkrichting |x| en een eerste-orde attack/release-detector:

  rect = fabs(x)
  c    = (rect > env) ? exp(-1 / (tau_attack * f_s))
                      : exp(-1 / (tau_release * f_s))
  env  = rect + (env - rect) * c

Daarnaast levert de 912 een optionele trigger-uitgang wanneer env >= threshold.

2. Domein- en foutcontract
- f_s <= 0 of niet-eindig                -> invalid_sample_rate
- tau_attack < 0, tau_release < 0        -> invalid_time
- threshold < 0 of niet-eindig           -> invalid_parameter
- x niet-eindig                          -> invalid_input
- env niet-eindig                        -> numeric_overflow
