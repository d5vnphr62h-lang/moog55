# Engine module increment: 911 envelope lane

This directory contains an isolated C11 module prototype for a 911-inspired contour generator.

- One m55_911_t is one independent envelope lane.
- Instantiate two instances per voice to provide separate filter and VCA contours.
- Trigger is edge-sensitive; gate is level-sensitive.
- Stages: initial delay, rise, decay, sustain, final decay.
- The model is an explicit digital contour approximation, not a claim of exact historical circuit behavior.
- It is not yet wired into m55_engine_render_f32 or the patch JSON schema.

Run the standalone host test:

    sh engine-c/modules/run_test_911.sh

The test validates stage progression, separate trigger/gate semantics, retrigger edge behavior, release, finite output and independent lanes.
