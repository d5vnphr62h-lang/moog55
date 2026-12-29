# Maintainer feedback — Claude firmware readiness/licence review

**Date:** 2026-12-17  
**Reviewed source:** `claude/firmware-readiness-licence-2026-12-17` @ `b14882be6e13c38ce93eb5807d9dc238bb455330`

## Accepted

- MPL-2.0 remains the project choice for new, original M55 code.
- According to the reported upstream terms, fm1-base may contain an application with its own licence.
- GPL-3.0-only RemoteFM1 code remains outside the MPL core; RemoteFM1 reuse remains controlled per file and pinned commit.
- The firmware interface and `APP_BLOCK 256u` were read in upstream source; they were not proven by an executed build.
- No fm1-base host build was run and no hardware was tested.

## Correction / decision

The owner has not provided an authorship or permission statement for the original FM-1 WebPlayer. Do not complete any statement on the owner's behalf.

**Decision: independently rewrite `web/index.html` and `web/style.css`**, preserving the existing FM-1 layout, DOM contracts and functional requirements. The original HTML remains a historical reference artefact only; no MPL licence is to be applied to it. The root `LICENSE` and SPDX headers remain blocked until the replacement files have been independently written and checked.

## Not yet performed

- No fm1-base host simulator build.
- No target firmware build.
- No firmware flash or recovery test.
- No System 55 module-graph integration.
- No changes to existing PRs or branches.

## Current project record

The full maintainer assessment is in `docs/FIRMWARE_READINESS_2026-12-17.md` on `main`.

This note is a technical feedback record, not an assignment/handoff for another AI.
