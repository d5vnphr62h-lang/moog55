/* M55 audio: AudioContext, the worklet engine, the FX chain and the scheduling helpers.
 * Chain: worklet -> make-up -> drive -> delay -> reverb -> limiter -> master -> destination
 * Chorus / phaser / SEL-reorder of the FM-1 FX page are NOT implemented in this build. */
'use strict';
const A = (() => {
  const a = { ctx: null, node: null, ready: false, meter: { scope: new Float32Array(256), env: [], lfo: 0 }, masterPot: 0.75, fxSig: '' };
  let nodes = null, irTimer = 0, irDecay = 0;

  function makeIR(ctx, decay) {
    const sr = ctx.sampleRate, len = Math.max(1, Math.floor(sr * Math.min(6, decay))), buf = ctx.createBuffer(2, len, sr);
    for (let ch = 0; ch < 2; ch++) {
      const d = buf.getChannelData(ch); let lp = 0;
      for (let i = 0; i < len; i++) {
        const t = i / len, white = Math.random() * 2 - 1;
        lp += (white - lp) * (0.55 - 0.45 * t);                     /* highs die first */
        d[i] = lp * Math.pow(1 - t, 3) * (i < sr * 0.012 ? i / (sr * 0.012) : 1);
      }
    }
    return buf;
  }
  function driveCurve(amount) {
    const n = 1024, c = new Float32Array(n), k = 1 + amount * 14;
    for (let i = 0; i < n; i++) { const x = i / (n - 1) * 2 - 1; c[i] = Math.tanh(k * x) / Math.tanh(k); }
    return c;
  }

  function capabilityError(code, message, cause) {
    const err = new Error(message);
    err.code = code;
    if (cause) err.cause = cause;
    return err;
  }
  a.capabilities = function () {
    const AC = window.AudioContext || window.webkitAudioContext;
    const proto = typeof AC === 'function' ? AC.prototype : null;
    const audioWorklet = !!(proto && typeof window.AudioWorkletNode === 'function' && ('audioWorklet' in proto));
    return {
      audioContext: typeof AC === 'function',
      audioWorklet,
      webMidi: typeof navigator !== 'undefined' && typeof navigator.requestMIDIAccess === 'function'
    };
  };
  a.start = async function () {
    if (a.ready && a.ctx && a.ctx.state !== 'closed') {
      if (a.ctx.state !== 'running') {
        try { await a.ctx.resume(); }
        catch (e) { throw capabilityError('AUDIO_CONTEXT_RESUME_FAILED', 'AudioContext kon niet worden hervat: ' + (e && e.message ? e.message : String(e)), e); }
      }
      if (a.ctx.state !== 'running') throw capabilityError('AUDIO_CONTEXT_RESUME_FAILED', 'AudioContext is niet actief (' + a.ctx.state + ').');
      return;
    }
    if (a.ready) { a.ready = false; a.node = null; nodes = null; a.ctx = null; }

    const caps = a.capabilities();
    if (!caps.audioContext) throw capabilityError('AUDIO_CONTEXT_UNAVAILABLE', 'Deze browser ondersteunt Web Audio niet. Open de webplayer in een recente Safari- of Chrome-versie.');
    if (!caps.audioWorklet) throw capabilityError('AUDIO_WORKLET_UNAVAILABLE', 'Deze browser ondersteunt AudioWorklet niet. De M55-audio-engine kan hier niet worden gestart.');

    const AC = window.AudioContext || window.webkitAudioContext;
    if (!a.ctx || a.ctx.state === 'closed') {
      try {
        a.ctx = new AC({ latencyHint: 'interactive' });
        a.unlockIOS();
      } catch (e) {
        a.ctx = null;
        throw capabilityError('AUDIO_CONTEXT_CREATE_FAILED', 'AudioContext kon niet worden aangemaakt: ' + (e && e.message ? e.message : String(e)), e);
      }
    }
    const ctx = a.ctx;
    try {
      if (!ctx.audioWorklet || typeof ctx.audioWorklet.addModule !== 'function') {
        throw capabilityError('AUDIO_WORKLET_UNAVAILABLE', 'AudioWorklet ontbreekt in deze AudioContext.');
      }
      /* iOS: create/resume the context synchronously from the user gesture before awaiting. */
      const resumed = ctx.state !== 'running' ? ctx.resume() : null;
      if (resumed) {
        try { await resumed; }
        catch (e) { throw capabilityError('AUDIO_CONTEXT_RESUME_FAILED', 'AudioContext kon niet worden hervat: ' + (e && e.message ? e.message : String(e)), e); }
      }
      if (ctx.state !== 'running') throw capabilityError('AUDIO_CONTEXT_RESUME_FAILED', 'AudioContext is niet actief (' + ctx.state + ').');

      if (window.M55_WORKLET_URL) {
        try { await ctx.audioWorklet.addModule(window.M55_WORKLET_URL); }
        catch (e) {
          if (typeof window.M55_WORKLET_SRC !== 'string' || !window.M55_WORKLET_SRC) throw e;
          await ctx.audioWorklet.addModule('data:text/javascript;base64,' + btoa(unescape(encodeURIComponent(window.M55_WORKLET_SRC))));
        }
      } else await ctx.audioWorklet.addModule('m55-worklet.js');
      if (typeof window.AudioWorkletNode !== 'function') {
        throw capabilityError('AUDIO_WORKLET_UNAVAILABLE', 'AudioWorkletNode ontbreekt in deze browser.');
      }

      a.node = new window.AudioWorkletNode(ctx, 'm55-processor', { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
      a.node.port.onmessage = (e) => { if (e.data && e.data.t === 'meter') a.meter = e.data; };
      const n = nodes = {};
      n.makeup = ctx.createGain(); n.makeup.gain.value = 3;
      n.drive = ctx.createWaveShaper(); n.drive.oversample = '2x'; n.drive.curve = driveCurve(0.01);
      n.driveDry = ctx.createGain(); n.driveWet = ctx.createGain(); n.driveSum = ctx.createGain();
      n.dly = ctx.createDelay(1.2); n.dlyFb = ctx.createGain(); n.dlyTone = ctx.createBiquadFilter(); n.dlyTone.type = 'lowpass'; n.dlyTone.frequency.value = 3800;
      n.dlyWet = ctx.createGain(); n.dlyDry = ctx.createGain(); n.dlySum = ctx.createGain();
      n.rev = ctx.createConvolver(); n.revWet = ctx.createGain(); n.revDry = ctx.createGain(); n.revSum = ctx.createGain();
      n.lim = ctx.createDynamicsCompressor(); n.lim.threshold.value = -6; n.lim.knee.value = 6; n.lim.ratio.value = 12; n.lim.attack.value = 0.003; n.lim.release.value = 0.12;
      n.master = ctx.createGain();
      a.node.connect(n.makeup);
      n.makeup.connect(n.driveDry); n.makeup.connect(n.drive); n.drive.connect(n.driveWet); n.driveDry.connect(n.driveSum); n.driveWet.connect(n.driveSum);
      n.driveSum.connect(n.dlyDry); n.driveSum.connect(n.dly); n.dly.connect(n.dlyTone); n.dlyTone.connect(n.dlyFb); n.dlyFb.connect(n.dly); n.dlyTone.connect(n.dlyWet);
      n.dlyDry.connect(n.dlySum); n.dlyWet.connect(n.dlySum);
      n.dlySum.connect(n.revDry); n.dlySum.connect(n.rev); n.rev.connect(n.revWet); n.revDry.connect(n.revSum); n.revWet.connect(n.revSum);
      n.revSum.connect(n.lim); n.lim.connect(n.master); n.master.connect(ctx.destination);
      a.setMaster(a.masterPot);
      a.ready = true;
    } catch (e) {
      a.ready = false;
      try { if (a.node) a.node.disconnect(); } catch (disconnectError) {}
      a.node = null; nodes = null;
      if (a.ctx === ctx) a.ctx = null;
      try { if (ctx.state !== 'closed') await ctx.close(); } catch (closeError) {}
      if (e && typeof e.code === 'string' && e.code.indexOf('AUDIO_') === 0) throw e;
      throw capabilityError('AUDIO_WORKLET_INIT_FAILED', 'AudioWorklet kon niet worden gestart: ' + (e && e.message ? e.message : String(e)), e);
    }
  };
  /* iOS plays Web Audio on the "ringer" channel (muted by the silent switch) unless a media element is playing */
  a.unlockIOS = function () {
    if (a.silent) { try { a.silent.play().catch(() => {}); } catch (e) {} return; }
    try {
      const el = document.createElement('audio'); el.setAttribute('playsinline', ''); el.loop = true; el.volume = 0.0001;
      const len = 8000, w = new DataView(new ArrayBuffer(44 + len * 2)); const s = (o, t) => { for (let i = 0; i < t.length; i++) w.setUint8(o + i, t.charCodeAt(i)); };
      s(0, 'RIFF'); w.setUint32(4, 36 + len * 2, true); s(8, 'WAVEfmt '); w.setUint32(16, 16, true); w.setUint16(20, 1, true); w.setUint16(22, 1, true);
      w.setUint32(24, 8000, true); w.setUint32(28, 16000, true); w.setUint16(32, 2, true); w.setUint16(34, 16, true); s(36, 'data'); w.setUint32(40, len * 2, true);
      el.src = URL.createObjectURL(new Blob([w.buffer], { type: 'audio/wav' })); el.play().catch(() => {}); a.silent = el;
    } catch (e) { /* best effort, untested on a real iPhone */ }
  };
  a.setMaster = function (pot) { a.masterPot = pot; if (nodes) nodes.master.gain.setTargetAtTime(pot * pot * 1.2, a.ctx.currentTime, 0.02); };
  a.post = function (msg, when) {
    if (!a.node) return;
    if (when != null) msg.f = Math.max(0, Math.round(when * a.ctx.sampleRate));
    a.node.port.postMessage(msg);
  };
  a.now = () => (a.ctx ? a.ctx.currentTime : 0);
  a.setPatch = (enginePatch) => a.post({ t: 'patch', patch: enginePatch });
  a.noteOn = (note, vel, when) => a.post({ t: 'on', note, vel }, when);
  a.noteOff = (note, when) => a.post({ t: 'off', note }, when);
  a.ext = (i, v, when) => a.post({ t: 'ext', i, v }, when);
  a.bend = (semis) => a.post({ t: 'bend', semis });
  a.panic = () => a.post({ t: 'panic' });

  a.setFx = function (fx) {
    if (!nodes) return; const t = a.ctx.currentTime, n = nodes, tc = 0.03;
    const sig = JSON.stringify(fx); if (sig === a.fxSig) return; a.fxSig = sig;
    if (fx.drive > 0) { n.drive.curve = driveCurve(fx.drive); n.driveWet.gain.setTargetAtTime(1, t, tc); n.driveDry.gain.setTargetAtTime(0, t, tc); }
    else { n.driveWet.gain.setTargetAtTime(0, t, tc); n.driveDry.gain.setTargetAtTime(1, t, tc); }
    n.dly.delayTime.setTargetAtTime(fx.dly.time, t, 0.05); n.dlyFb.gain.setTargetAtTime(Math.min(0.9, fx.dly.fb), t, tc);
    n.dlyWet.gain.setTargetAtTime(fx.dly.mix, t, tc); n.dlyDry.gain.setTargetAtTime(1 - 0.35 * fx.dly.mix, t, tc);
    n.revWet.gain.setTargetAtTime(fx.rev.mix * 1.6, t, tc); n.revDry.gain.setTargetAtTime(1 - 0.4 * fx.rev.mix, t, tc);
    if (fx.rev.mix > 0 && (Math.abs(fx.rev.decay - irDecay) > 0.05 || !n.rev.buffer)) {
      clearTimeout(irTimer); irTimer = setTimeout(() => { irDecay = fx.rev.decay; n.rev.buffer = makeIR(a.ctx, fx.rev.decay); }, n.rev.buffer ? 200 : 0);
    }
  };
  return a;
})();
