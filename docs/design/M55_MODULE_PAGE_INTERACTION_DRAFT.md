# M55 module-page interaction — owner review draft

**Status:** Draft / no UI behavior changed  
**Baseline:** PR #203 HEAD `24aa83f24d8ba105e69e96153030874a406c3512`  
**Scope:** Native M55 firmware module navigation and parameter editing. The existing M55 HOME view remains the visual and interaction foundation.

## 1. Non-negotiable visual contract

- Preserve the existing M55 HOME composition, module arrangement, patch overview, physical-style knobs, labels and patch-cable visual language.
- Do not replace HOME with an FMini-1 or Minimoog-style page layout.
- HOME continues to represent the complete System 55 patch; module pages are the detailed editing views.
- A module page may expose only parameters that exist in the current DSP/firmware data model. Do not invent controls to fill unused knob positions.
- No FMini-1 source code is reused or adapted.

## 2. Current navigation, verified in `firmware/app/app.c`

| Control | Current module-page role |
|---|---|
| ALGORITHM | Changes the System 55 module family/group |
| SELECT | Selects an instance/page within the current family |
| K1–K4 | Directly edit the four parameter positions shown on the current module page |
| HOME | Returns to the full module overview |
| EDIT | Enters the large module view from HOME; current handler sets `edit_mode = 1` |

Navigation is separate from parameter editing. ALGORITHM and SELECT do not themselves alter patch/DSP values.

Current groups are OSC, MIX, FILTER, ENVELOPE, MODULATION, AMPLIFIER, FX, VOICE and PATCHING. The HOME cursor has 12 module stops; FX has a second stop for REVERB.

## 3. Current knob assignment inventory

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| VCO 1–3 | Waveform | Frequency | Pulse width | FM index |
| MIX | VCO1 level | VCO2 level | VCO3 level | Noise level |
| NOISE | Level | Noise mode | — | — |
| VCF | Cutoff | Resonance | — | — |
| ADSR LEGACY | Attack | Decay | Sustain | Release |
| EG-A / EG-B | Attack | Decay | Sustain | Release |
| LFO | Waveform | Rate | Pitch modulation | Amplitude modulation |
| VCA / OUT | Curve | VCA gain | Glide | Master |
| FX | Drive | Delay mix | Delay time | Delay feedback |
| REVERB | Reverb mix | Decay | — | — |
| 952 MODE | Mode | Priority | Retrigger | — |
| PATCH CABLES | Read-only in current slice | Read-only | Read-only | Read-only |

An em dash means the current page has no implemented assignment for that encoder. It must remain inert until a supported and useful parameter is identified.

## 4. Recommended interaction rules

1. Keep K1–K4 direct and predictable: each knob controls only the parameter labelled beside it on the visible page.
2. Keep ALGORITHM and SELECT navigation-only. Do not overload either encoder with hidden parameter focus while the current family/page navigation contract is in place.
3. Preserve page-local parameter meaning. Moving between pages must not silently change which physical knob controls an unrelated parameter.
4. For discrete controls (waveform, noise mode, VCA curve, 952 mode/priority/retrigger), show the current selected value clearly and make one encoder detent correspond to one discrete step.
5. For unsupported positions, show a clear unassigned state rather than a misleading value or an apparently active knob.
6. Keep the patch-cable view explicitly read-only until cable editing has a separate owner-approved interaction and test contract.
7. Parameter edits must remain bounded, deterministic and reflected immediately in both the module display and HOME overview.
8. No-op detents must not mark the patch dirty; real edits must set the marker and a clean preset reload must clear it.

## 5. Open owner decision: edit lock semantics

At the audited source baseline, `edit_mode` is set when EDIT is pressed and used by rendering, but there is no corresponding check in the K1–K4 parameter-edit path and no clear/toggle path in the inspected handler. Module-page knob changes are described in the source as always live-editable.

This is not being silently changed in this draft. Confirm the intended firmware contract:

- **A. EDIT is only a view-entry/visual state:** module pages remain live-editable (current implementation).
- **B. EDIT is a true parameter lock:** navigation remains available, but K1–K4 are ignored unless EDIT is enabled; a defined control must turn the lock off again.

Do not infer the WebPlayer's Edit On/Off behavior as proof of the physical firmware contract; validate the two workstreams separately.

## 6. Acceptance tests before implementation

- HOME framebuffer/layout remains unchanged except for live parameter values and the existing dirty marker.
- ALGORITHM traverses the nine module groups in both directions without changing DSP state.
- SELECT traverses instances/pages within the selected group in both directions.
- K1–K4 change only their assigned parameter; all unsupported knob positions are inert.
- Discrete parameter detents move exactly one valid state and wrap/clamp as specified.
- Page navigation is non-destructive and remains available under the chosen edit-lock semantics.
- Every real parameter edit updates the engine and HOME representation; every no-op leaves the patch clean.
- Save/reload preserves supported parameters and clears the dirty marker.
- Host simulator screenshots cover HOME, VCO, MIX, VCF, EG-A/EG-B, LFO, VCA, FX/REVERB, NOISE, 952 and PATCH CABLES.
- Target package and static recovery audit pass; physical hardware behavior remains a separate owner-run acceptance step.

## 7. Explicitly out of scope

- Replacing or rearranging the M55 HOME view.
- Copying FMini-1 page geometry, labels, visual style or source code.
- Adding speculative DSP controls (for example a second filter envelope, HPF, extra VCF controls or FX parameters) without engine support.
- Changing factory patch sound design or preset-bank contents.
- Merging PR #203, flashing hardware or changing licensing.
