# M55 v1.2 validator CI — follow-up run notes

- Run 50817266900 on commit `b567d628cc5e6c6a3f04ab0e3ff87cb1c609a5d1`: 65 passed, 1 failed, 0 TODO.
- The remaining failure was A2-1's test for a non-string module type. It supplied an explicit `undefined` property, which the new Strict JSON boundary correctly rejects before module-schema validation. The test incorrectly expected the later `module type must be a string` diagnostic.
- Corrected by separating three cases: missing type (module-schema error), JSON values of the wrong type (module-schema error), and explicit `undefined` (Strict JSON-only error).
- A further CI run is required on the current head. No pass is claimed yet.
