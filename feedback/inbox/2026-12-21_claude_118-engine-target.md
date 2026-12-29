# 2026-12-21 Claude: Capability Vocabulary and engineTarget in the Registry

With owner approval (the chat records this): `integrated`/`isolated`/`planned` + `engineTarget` per port, in `web/m55-v1-2/m55_v1_2_schema.mjs`.

🟢 Executed (Node v22), all exit 0: base 7/7; negative 6 + 2 todo; a2_1 5/5; a2_2 6/6; a2_3 6/6; a2_4 7/7; a2_5 8/8; probe script exit 0.

Mutation check: a falsified engine name and VCO3-LIN_FM claim make a2_5 fail (2 tests); registry then restored.

Behavior change: `911_EG` is now not playable in strict mode (Classic Lead is invalid in strict mode, structurally valid). No hardware test, no CI.
