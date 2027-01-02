# WebPlayer audio-input audit — 2027-01-02

## Scope

Read-only audit of microphone and audio-file input on the standalone WebPlayer candidate at PR #207 head `ab514734908217ace7eb041ea3746ac7504c7677`.

This document records implementation evidence and proposes a separate implementation contract. It does not authorize merge, deployment, firmware changes, or production AudioGraph integration.

## Findings

### 1. No microphone capture path is present in the inspected runtime

- `web/ui.js` contains no `navigator.mediaDevices.getUserMedia`, `MediaStream`, `MediaStreamAudioSourceNode`, or equivalent microphone acquisition path.
- `web/audio.js` constructs the production `AudioWorkletNode` with `numberOfInputs: 0`.
- The worklet output is connected to the effects chain and destination; no external capture source is connected to the DSP graph.
- Therefore microphone input is not implemented in this candidate. This is stronger than saying that permission or device testing is incomplete: the runtime path is absent.

### 2. No audio-file ingestion path is present in the inspected runtime

- `web/index.html` does not expose an audio-file input control.
- `web/ui.js` has no file-selection, decode, or playback path using `File`, `FileReader`, `URL.createObjectURL`, or `decodeAudioData` for user audio.
- `web/audio.js` contains no user-file source node or file playback lifecycle.
- Therefore user-selected audio-file input is not implemented in this candidate.

### 3. AudioGraph is not an input implementation

- `web/audio-graph.js` explicitly describes itself as validation/compiler infrastructure only.
- It declares patch endpoints for synth modules, but does not acquire external audio, decode files, instantiate source nodes, or connect a compiled graph to the production worklet.
- Its tests establish graph validation and deterministic compilation only. They do not establish microphone/file input or audible routing.

## Consequence

The current WebPlayer is a self-contained synthesizer with a fixed production audio chain. It is not yet an audio processor for live microphone input or imported audio files.

The existing successful Chromium smoke tests and unit tests do not contradict this finding: they validate the implemented synthesizer path, not missing external-input features.

## Recommended separate implementation tracks

### A. Microphone input

1. Add explicit user-gesture initiated input selection and `getUserMedia({audio: ...})` acquisition.
2. Enumerate audio-input devices only after permission where required; handle permission denied, no device, device removed, and stream-ended states.
3. Connect the selected `MediaStreamAudioSourceNode` through an explicit input stage with bounded gain and mute/bypass controls.
4. Define monitoring and feedback prevention; do not connect an unbounded live input directly to output.
5. Provide deterministic teardown: stop all media tracks, disconnect nodes, clear references, and restore the synth-only route.
6. Keep microphone acquisition separate from MIDI and from the AudioGraph validator.

### B. Audio-file input

1. Add an explicit file picker with a documented allowlist of supported audio MIME/container formats.
2. Decode with `AudioContext.decodeAudioData` and report unsupported/corrupt files and resource limits.
3. Use a controllable source lifecycle (load, play, pause, stop, seek, loop, unload) and release decoded buffers on unload.
4. Define sample-rate/channel handling and bounded duration/decoded-memory policy for mobile devices.
5. Keep file playback distinct from microphone capture and from MIDI.

### C. Integration boundary

- First implement and test input-source lifecycle independently of free modular patching.
- Then define a narrow, explicit input-stage contract for any later DSP/AudioGraph integration.
- Do not claim arbitrary patch routing until the production renderer consumes the compiled graph and audible-route tests pass.
- Do not modify the firmware or infer firmware behavior from the WebPlayer.

## Acceptance tests required before claiming completion

### Shared input lifecycle

- Source starts only after a clear user action.
- Repeated start/stop is idempotent and does not leak nodes, tracks, or object URLs.
- Switching sources tears down the previous source before activating the next.
- AudioContext suspension/resume is handled without falsely reporting an active input.
- Muting/bypass produces the specified output and does not leave a feedback path.

### Microphone

- Permission granted, denied, dismissed, and revoked.
- No microphone present; device removed while active; device reconnected.
- Mono and stereo devices; sample-rate mismatch.
- Track end and app/page backgrounding.
- iOS Safari and MIDIWeb Browser tested separately on a real device.

### Audio file

- Valid supported file; unsupported type; corrupt/truncated file; zero-length file.
- Large-file/resource-limit rejection without freezing the UI.
- Play/pause/stop/seek/loop and unload.
- Decode error and AudioContext interruption.
- iOS real-device tests, including memory and lifecycle behavior.

## Current status

| Capability | Candidate status | Evidence |
|---|---|---|
| Internal synthesizer audio | Implemented | `web/audio.js`, worklet and successful browser smoke |
| Microphone capture | Not implemented | No capture API path; worklet has zero inputs |
| Audio-file import/playback | Not implemented | No file control/decode/source lifecycle |
| AudioGraph validation/compiler | Implemented as validator/compiler | `web/audio-graph.js` and unit tests |
| AudioGraph production DSP routing | Not implemented | Explicit module comment; fixed production chain |

## Change control

This is an audit-only record. Implementation should be proposed in separate, reviewable changes. No merge, deployment, or release is included.
