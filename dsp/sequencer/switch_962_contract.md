# 962 — Sequential Switch 3-to-1 (draft, audited)

State index is one of 0, 1, 2. `shift` advances modulo three; `select(k)`
sets a valid index. Processing validates the current stored index and all three
inputs before applying an optional shift. Invalid inputs never change state.
The output is the selected input after the optional shift.

Status: draft; implementation_status: not_released; allowed_in_production: false.
