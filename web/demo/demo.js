// Demo and smoke test for the Web build: a keyboard, the parameter table, and
// the checks in docs/REQUIREMENTS.md (user-gesture start, chord, scheduled
// events, timbre change, mute, background/resume, polyphony cap).
import { createResonantSynth } from './resonant-synth.js';

const $ = (id) => document.getElementById(id);
let ctx, synth, out;
let octave = 4;

const status = (text) => { $('status').textContent = text; };
document.querySelectorAll('[data-needs-audio]').forEach((b) => { b.disabled = true; });

$('start').addEventListener('click', async () => {
  if (ctx) {
    if (ctx.state === 'running') { await ctx.suspend(); $('start').textContent = 'Resume audio'; }
    else { await ctx.resume(); $('start').textContent = 'Suspend audio'; }
    showState();
    return;
  }
  $('start').disabled = true;
  try {
    ctx = new AudioContext({ latencyHint: 'interactive' });
    synth = await createResonantSynth(ctx);
    out = ctx.createGain();
    synth.connect(out).connect(ctx.destination);
    synth.onvoices = (n) => { $('voices').textContent = `Voices: ${n} / ${synth.maxVoices}`; };
    await ctx.resume();
    ctx.onstatechange = showState;
    buildParams();
    document.querySelectorAll('[data-needs-audio]').forEach((b) => { b.disabled = false; });
    $('start').textContent = 'Suspend audio';
    showState();
  } catch (err) {
    status(`Could not start: ${err.message}`);
    console.error(err);
  } finally {
    $('start').disabled = false;
  }
});

function showState() {
  status(`${ctx.state} · ${ctx.sampleRate} Hz · base latency ${(ctx.baseLatency * 1000).toFixed(1)} ms`);
}

// Background tabs: suspend to save battery, resume on return (the synth keeps its state).
document.addEventListener('visibilitychange', () => {
  if (!ctx) return;
  if (document.hidden) ctx.suspend();
  else if ($('start').textContent === 'Suspend audio') ctx.resume();
});

// --- keyboard -------------------------------------------------------------
const WHITE = [0, 2, 4, 5, 7, 9, 11];
const keysEl = $('keys');
const keyEls = new Map();
function buildKeys() {
  keysEl.innerHTML = '';
  keyEls.clear();
  const first = 12 * (octave + 1), last = first + 24;
  const whites = [];
  for (let n = first; n <= last; n++) if (WHITE.includes(n % 12)) whites.push(n);
  const w = 100 / whites.length;
  for (let n = first; n <= last; n++) {
    const el = document.createElement('div');
    const isWhite = WHITE.includes(n % 12);
    el.className = `key ${isWhite ? 'white' : 'black'}`;
    const wi = whites.filter((x) => x < n).length;
    el.style.left = isWhite ? `${wi * w}%` : `${wi * w - w * 0.3}%`;
    el.style.width = isWhite ? `${w}%` : `${w * 0.6}%`;
    if (n % 12 === 0) el.innerHTML = `<span>C${n / 12 - 1}</span>`;
    el.dataset.note = n;
    keysEl.appendChild(el);
    keyEls.set(n, el);
  }
}
buildKeys();

const down = new Map(); // pointerId -> note
function velocityFromPointer(e, el) {
  const r = el.getBoundingClientRect();
  return 0.25 + 0.7 * Math.min(1, Math.max(0, (e.clientY - r.top) / r.height)); // lower on the key = louder
}
keysEl.addEventListener('pointerdown', (e) => {
  const el = e.target.closest('.key');
  if (!el || !synth) return;
  keysEl.setPointerCapture(e.pointerId);
  const note = Number(el.dataset.note);
  down.set(e.pointerId, note);
  el.classList.add('down');
  synth.noteOn(note, velocityFromPointer(e, el));
});
const pointerUp = (e) => {
  const note = down.get(e.pointerId);
  if (note === undefined) return;
  down.delete(e.pointerId);
  keyEls.get(note)?.classList.remove('down');
  synth.noteOff(note);
};
keysEl.addEventListener('pointerup', pointerUp);
keysEl.addEventListener('pointercancel', pointerUp);

const QWERTY = 'awsedftgyhujk';
const held = new Set();
window.addEventListener('keydown', (e) => {
  if (!synth || e.repeat || e.metaKey || e.ctrlKey || e.target.tagName === 'INPUT') return;
  if (e.key === 'z' && octave > 1) { octave--; buildKeys(); return; }
  if (e.key === 'x' && octave < 6) { octave++; buildKeys(); return; }
  const i = QWERTY.indexOf(e.key);
  if (i < 0) return;
  const note = 12 * (octave + 1) + i;
  held.add(e.key);
  keyEls.get(note)?.classList.add('down');
  synth.noteOn(note, 0.7);
});
window.addEventListener('keyup', (e) => {
  const i = QWERTY.indexOf(e.key);
  if (i < 0 || !held.has(e.key)) return;
  held.delete(e.key);
  const note = 12 * (octave + 1) + i;
  keyEls.get(note)?.classList.remove('down');
  synth.noteOff(note);
});

// --- integration checks ---------------------------------------------------
$('chord').addEventListener('click', () => {
  const t = ctx.currentTime + 0.05;
  [48, 55, 60, 64, 67].forEach((n, i) => synth.play(n, 0.55, 1.5, t + i * 0.012));
});

$('sequence').addEventListener('click', () => {
  // What a game does: events scheduled ahead on the audio clock.
  const t0 = ctx.currentTime + 0.1, beat = 0.35;
  const line = [64, 67, 71, 72, 71, 67, 64, 62, 60, 62, 64, null, 67, null, 60, null];
  line.forEach((n, i) => { if (n !== null) synth.play(n, 0.45 + 0.3 * ((i % 4) === 0), beat * 0.9, t0 + i * beat); });
  [36, 43, 40, 43].forEach((n, i) => synth.play(n, 0.4, beat * 3.5, t0 + i * beat * 4));
});

$('stress').addEventListener('click', () => {
  const t0 = ctx.currentTime + 0.05;
  for (let i = 0; i < 40; i++) synth.play(40 + ((i * 7) % 48), 0.5, 2.0, t0 + i * 0.03);
});

$('sweep').addEventListener('click', () => {
  const t0 = ctx.currentTime + 0.05;
  for (let i = 0; i < 16; i++) {
    synth.play(57 + (i % 2) * 7, 0.6, 0.3, t0 + i * 0.25);
    synth.setParam('hardness', i / 15, t0 + i * 0.25);
  }
  synth.setParam('hardness', paramValue('hardness'), t0 + 4.2);
});

$('alloff').addEventListener('click', () => synth.allNotesOff());
$('panic').addEventListener('click', () => synth.panic());
$('mute').addEventListener('click', () => {
  const muted = out.gain.value > 0;
  out.gain.setTargetAtTime(muted ? 0 : 1, ctx.currentTime, 0.01);
  $('mute').textContent = muted ? 'Unmute' : 'Mute';
});

// --- parameters, generated from the core's table ------------------------
const sliders = new Map();
const toSlider = (p, v) => p.log ? Math.log(v / p.min) / Math.log(p.max / p.min) : (v - p.min) / (p.max - p.min);
const fromSlider = (p, x) => p.log ? p.min * Math.pow(p.max / p.min, x) : p.min + x * (p.max - p.min);
const fmt = (p, v) => `${v.toFixed(Math.abs(v) >= 10 ? 1 : 2)}${p.unit ? ' ' + p.unit : ''}`;
function paramValue(id) { return synth.getParam(id); }

function buildParams() {
  const box = $('params');
  box.innerHTML = '';
  for (const p of synth.params) {
    const wrap = document.createElement('label');
    wrap.className = 'param';
    wrap.innerHTML = `<span>${p.name}</span><output></output><input type="range" min="0" max="1" step="0.001">`;
    const input = wrap.querySelector('input'), output = wrap.querySelector('output');
    const show = (v) => { input.value = toSlider(p, v); output.textContent = fmt(p, v); };
    input.addEventListener('input', () => {
      const v = fromSlider(p, Number(input.value));
      synth.setParam(p.id, v);
      output.textContent = fmt(p, v);
    });
    show(synth.getParam(p.id));
    sliders.set(p.id, show);
    box.appendChild(wrap);
  }
}
$('defaults').addEventListener('click', () => {
  for (const p of synth.params) { synth.setParam(p.id, p.default); sliders.get(p.id)(p.default); }
});
