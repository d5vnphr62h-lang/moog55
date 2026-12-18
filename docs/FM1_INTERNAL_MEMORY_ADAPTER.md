# FM-1 internal-memory adapter: compatibility decision

Date: 18 December 2026

## Decision

Do **not** write M55 Pocket JSON patches into the stock FM-1 or FM1 Open project-slot protocol. The existing M55 patch schema is not an FM1 Open project file, and the published Open project protocol is not a generic arbitrary-blob store.

Keep the current M55 12-factory + 4-user bank in browser storage, with INIT as a separate work buffer. A hardware memory adapter must target a future M55-specific firmware ABI, advertised by an explicit capability handshake.

## What the public FM1 Open implementation actually stores

The public `m-vave/fm1_open` source describes an eight-track groovebox project format. Its `app/instrument.h` defines 16 project slots and a 4,064-byte project structure; an optional tuning extension adds 200 bytes. The project structure contains eight track presets, step sequences, tempo, effects, and arrangement state. Its source types are DX7, 303, 808, PSG, Pluck and Sampler—not the M55 modular voice graph.

Relevant upstream references:

- [FM1 Open README](https://github.com/m-vave/fm1_open/blob/main/README.md)
- [Project and slot structure: app/instrument.h](https://github.com/m-vave/fm1_open/blob/main/app/instrument.h)
- [Project transfer commands: app/transfer.c](https://github.com/m-vave/fm1_open/blob/main/app/transfer.c)
- [Project serialization and validation: app/project.c](https://github.com/m-vave/fm1_open/blob/main/app/project.c)
- [Official workbench](https://open.m-vave.com/fm1-workbench)

The published project-transfer SysEx interface is a specific FM1 Open protocol. It has a capability/slot query, current-working-project export/import, chunked transfer, CRC validation, slot save/load and slot-name query. The workbench's “Save to device” path writes a selected project slot and performs read-back validation. This protocol operates on the Open groovebox project structure; it does not accept an arbitrary M55 JSON object.

## Why direct reuse is unsafe

1. M55 patches describe VCOs, MIX, a 904A-style filter, VCA, 911 EG-A/EG-B, LFO and typed patch cables.
2. FM1 Open project files describe eight groovebox tracks and one of six unrelated sound engines.
3. The 4,064-byte project transfer is validated and applied as a complete groovebox project. Sending M55 JSON or wrapping it in a fake `.fm1` file would be rejected or risk replacing a real project.
4. The Open project-slot protocol is not evidence that stock FM-1 firmware exposes the same commands.
5. Gemini's GarageBand test validates native iOS CoreMIDI note input only. It does not validate browser Web MIDI, SysEx access, encoder CC, or M55 memory writes.

The official workbench itself documents a separate USB-MIDI/SysEx device-save flow and read-back verification. That is useful evidence that compatible Open firmware can manage its own project memory, but it does not establish compatibility with the M55 patch schema.

## Required M55-specific firmware ABI

When the M55 firmware workstream is ready, define a separate, versioned storage protocol. Minimum contract:

- `CAPABILITIES`: protocol version, M55 patch-schema version, slot count, maximum payload, checksum algorithm and supported operations.
- `READ_SLOT`: return metadata and a checksummed patch payload without changing the active working patch.
- `WRITE_BEGIN`: explicit slot ID, schema version, payload length and transaction ID.
- `WRITE_CHUNK`: strictly ordered chunks with offsets and per-chunk bounds.
- `WRITE_COMMIT`: whole-payload CRC, atomic slot commit and returned generation.
- `VERIFY_SLOT`: read-back checksum and schema validation.
- `ABORT`: discard incomplete staging data without changing the previous slot.

The firmware must use staging/commit semantics so power loss cannot leave a half-written user patch. The browser adapter must require a successful M55 capability response before enabling any write. Unknown or stock firmware must return “unsupported” without sending write commands.

## Host support boundary

- Desktop Chrome/Edge and compatible Android browsers may expose Web MIDI with SysEx permission; test each host separately.
- iOS Safari and Chrome run on WebKit and do not provide the native Web MIDI API used by this browser adapter. GarageBand's native CoreMIDI path is a separate host integration.
- BLE-MIDI note input and USB-MIDI note input do not prove encoder CC or SysEx support.
- No stock-firmware encoder, browser-Web-MIDI or M55 internal-memory write claim is made.

## Status

The browser patch bank, explicit USER-slot save confirmation and source-template import flow are implemented separately. The M55-specific internal-memory adapter remains **blocked on the M55 firmware protocol and a matching hardware test**. This is an intentional compatibility boundary, not a missing fallback to the unrelated FM1 Open project format.
