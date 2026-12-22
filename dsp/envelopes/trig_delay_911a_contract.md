# 911A — Dual Trigger Delay (draft, audited)

Two independent channels (0 and 1). Each channel detects a rising edge:
`rising_edge = trigger_in != 0 && prev_trigger == 0`; every call updates
`prev_trigger = (trigger_in != 0)`. A held-high input does not retrigger.
A new rising edge while DELAYING or ACTIVE restarts that channel's delay.

Sample counts use nearest-integer rounding, `floor(seconds * sample_rate + 0.5)`.
Both products must be finite and in [0, INT_MAX]. Width is at least one sample.

Timing:
- On a rising edge with zero delay, enter ACTIVE and output true on that same
  sample; decrement the width counter on that sample.
- On a rising edge with delay N>0, enter DELAYING, decrement once on the edge
  sample, and output false. When the counter reaches zero, enter ACTIVE but
  still output false on that sample. The first true output is the next sample,
  exactly N sample intervals after the rising-edge sample.
- ACTIVE outputs true and decrements once per sample. Exactly N_width consecutive
  samples are true, including the first ACTIVE output sample; then state is IDLE.

Errors: invalid sample rate, invalid time, invalid channel, or numeric overflow.
All validation precedes parameter/state mutation. This is a software timing
contract, not evidence of historical electrical trigger thresholds.

Status: draft; implementation_status: not_released; allowed_in_production: false.
