# M55 Pocket — iOS diagnostics and web hosting

## One webplayer, one public URL

The GitHub Pages workflow `.github/workflows/pages.yml` builds `dist/m55-pocket.html` and publishes it as `index.html`. This makes the project root the single intended browser entry point:

`https://d5vnphr62h-lang.github.io/moog55/`

The URL is live only after GitHub Pages is configured to use **GitHub Actions** and a successful deployment has completed. Do not send users to a GitHub `blob` URL as if it were a runnable web app. The standalone `dist/m55-pocket.html` is the same player in one-file form.

## Diagnostics

Open the small **DIAG** control at the lower-right of the webplayer. It records:

- iOS/browser feature detection, secure-context status, visibility and network lifecycle.
- AudioContext state/sample rate and whether the AudioWorklet node exists.
- MIDI input bytes/events and outbound FM1LINK messages, using the existing FM1LINK callbacks and output methods.
- JavaScript errors, rejected promises, disconnect/visibility lifecycle events.
- A bounded event log (250 events) and a JSON report containing the most recent 100.

The observer is deliberately passive: it does not call `navigator.requestMIDIAccess`, does not replace a MIDI input's `onmidimessage` handler, and does not wrap or replace the global AudioContext constructor. It observes the MIDI access object already owned by FM1LINK.

### iOS limitations

iOS can suspend JavaScript timers and Web Audio when the page is backgrounded or the screen locks. The diagnostics panel therefore records lifecycle transitions and resumes observation when the page becomes visible; it is not a continuous background recorder. Keep the webplayer in the foreground during a test and export the JSON before closing the page.

A capability flag is not proof of a connected FM-1. The diagnostic distinguishes browser API availability from a granted MIDI access object and enumerated ports.

### Transport status

- USB-C MIDI: uses Web MIDI where the browser/runtime exposes it. WebUSB availability is reported separately and is not treated as MIDI support.
- BLE-MIDI: uses the same Web MIDI port model where the OS/browser exposes BLE MIDI as a MIDI endpoint. Web Bluetooth is reported separately and is not treated as a drop-in MIDI implementation.
- Wi-Fi: no Wi-Fi transport implementation is claimed. The diagnostic reports browser network state only. Any AC791N Wi-Fi bridge remains a separate R&D task.

Chrome on iOS uses WebKit. If `navigator.requestMIDIAccess` is absent, the webplayer cannot establish a direct browser MIDI connection to the FM-1 through that runtime; DIAG will make this explicit. The virtual synth/audio interface can still run independently.

## Verification labels

Host tests and CI do not establish physical FM-1 USB-C/BLE/Wi-Fi compatibility. Mark physical tests **NOT RUN** until real hardware captures are supplied. Never interpret a desktop Web MIDI test as proof of iPhone browser support.
