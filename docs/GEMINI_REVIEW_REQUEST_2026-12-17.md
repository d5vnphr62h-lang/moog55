# M55 Pocket — Gemini review request

You are reviewing the M55 Pocket project: an original Moog System 55-inspired modular synthesizer controlled by the M-VAVE FM-1. The repository is canonical; Google Drive is only a handoff area. Do not introduce Roland S-760 material.

## Fixed constraints
- FM-1 layout: 240×240 logical display, eight encoders, twelve function keys, octave controls and exactly 27 musical keys F3–G5 (16 white + 11 black). Keys are musical input, never menus.
- Internal memory only; no SD card.
- Preserve all 13 existing patches and provenance.
- Freeze `dsp-c/` at v0.3.1.
- M55-authored core code uses MPL-2.0. Preserve upstream notices; GPL-3.0-only RemoteFM1 code must stay outside the MPL core.
- Browser, iOS/AUv3 and physical firmware are separate targets. No parity or hardware claims without separate tests.
- Do not merge PRs, delete branches, or remove historical assets.

## New source bundle (17 Dec 2026)
The owner supplied `M55_Pocket_Chat_Handoff_2026-12-17_COMPLETE.zip`, containing:
- standalone v0.8 HTML/CSS/JS source and an older source snapshot (same byte length but different SHA-256);
- 13 Claude JSON patches in a compressed asset;
- System 55 front-panel reference image;
- Floot wrapper source and project instructions;
- Dutch project handoff, chat context and history summary.
Also supplied three PDFs specifying 960/961/962, JSON validation/test matrix, and 921A/921B/911/902 semantics.

The ZIP is a source snapshot, not a licence grant. The existing repository audit identifies unresolved provenance for original FM-1 UI code copied into `web/index.html` and `web/style.css`. Do not relicense/import the full archived UI until rights are confirmed or code is replaced.

## Your independent review
Please inspect the repository and supplied handoff documents, then:
1. Compare archived v0.8 with current repository and identify missing/new features.
2. Verify UI contract and 27-key F3–G5 map.
3. Separate historical Moog 960 (3×8, NORMAL/SKIP/STOP) from digital FM-1 Pattern Mode (16 steps + swing) and separate ARP as a digital extension.
4. Review 921A internal pitch/PWM buses, 921B FM/PWM/sync, 911 T1/T2/Esus/T3 switch-state behaviour, 902 independent instances, 961 signal conversion and 962 24-stage chain.
5. Check 13-patch compatibility and migration without data loss.
6. Identify realtime safety, event queue, STOP/PANIC and test gaps.
7. Review licensing/provenance and preserve MPL/GPL boundaries.
8. Give a prioritized implementation sequence and acceptance tests.
9. Classify repository clutter without deleting unique historical evidence.

## Important status discipline
The new 960/961/962 tests are NOT TESTED. The handoff's older PASS/FAIL results come from a prior audit and must not be presented as newly reproduced. Physical FM-1 USB/BLE, iPhone, Android and GarageBand/AUv3 remain unverified unless independently tested.

Please return a concise report with evidence, file/line references, severity, unresolved questions and proposed next steps. Do not make unreviewed broad code changes.
