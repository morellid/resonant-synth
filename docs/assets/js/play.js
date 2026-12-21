// Play page: the Web build of Resonant Synth (assets/synth/), the nine demo
// sounds as presets, a keyboard and the controls. Audio starts on the first
// gesture, as browsers require.
import { createResonantSynth } from '../synth/resonant-synth.js';

const root = document.getElementById('synth');
const $ = (id) => document.getElementById(id);
const base = root.dataset.base;
const presets = [...root.querySelectorAll('.preset')];
const track = (event, props) => { if (window.posthog && window.posthog.capture) window.posthog.capture(event, props); };

let ctx = null, synth = null, starting = null;
let current = null; // selected preset button
let octave = 4;
let example = null; // { timer } while an example plays
const sliders = new Map();
const values = {}; // what the controls show; the synth gets them when it starts

// The parameter table comes from the engine itself (the same wasm the worklet
// runs), read here at load so the controls show before any sound is started.
let specs = [];
const tableReady = fetch(base + 'resonant.wasm')
  .then((r) => r.arrayBuffer())
  .then((bytes) => WebAssembly.instantiate(bytes, {}))
  .then(({ instance }) => {
    const ex = instance.exports;
    ex._initialize();
    const mem = new Uint8Array(ex.memory.buffer);
    const cstr = (ptr) => { let s = ''; while (mem[ptr]) s += String.fromCharCode(mem[ptr++]); return s; };
    specs = Array.from({ length: ex.rs_param_count() }, (_, i) => ({
      id: cstr(ex.rs_param_id(i)), name: cstr(ex.rs_param_name(i)), unit: cstr(ex.rs_param_unit(i)),
      min: ex.rs_param_min(i), max: ex.rs_param_max(i), default: ex.rs_param_default(i), log: ex.rs_param_log(i) === 1,
    }));
    buildControls();
    applyPreset(current, false);
  })
  .catch((err) => status(`${root.dataset.failed} ${err.message}`));

// --- audio ----------------------------------------------------------------
function status(text) { $('status').textContent = text; }

// Must be called from a user gesture: the context is created and resumed inside it.
function ensureAudio() {
  if (starting) return starting;
  const AC = window.AudioContext || window.webkitAudioContext;
  if (navigator.audioSession) navigator.audioSession.type = 'playback'; // iOS: play with the ring switch on silent
  ctx = new AC({ latencyHint: 'interactive' });
  ctx.resume();
  status(root.dataset.loading);
  starting = tableReady
    .then(() => createResonantSynth(ctx, { wasmUrl: base + 'resonant.wasm', processorUrl: base + 'resonant-processor.js', params: values }))
    .then((s) => {
      synth = s;
      synth.connect(ctx.destination);
      synth.onvoices = (n) => status(`${n} / ${synth.maxVoices} ${root.dataset.voices}`);
      $('start').hidden = true;
      status(root.dataset.ready);
      track('synth_start', { sample_rate: ctx.sampleRate });
      return synth;
    })
    .catch((err) => {
      status(`${root.dataset.failed} ${err.message}`);
      starting = null;
      throw err;
    });
  return starting;
}

document.addEventListener('visibilitychange', () => {
  if (!ctx) return;
  if (document.hidden) { stopExample(); ctx.suspend(); } else ctx.resume();
});

// --- presets --------------------------------------------------------------
function selectPreset(btn, user) {
  current = btn;
  presets.forEach((b) => b.setAttribute('aria-checked', String(b === btn)));
  $('preset-note').textContent = btn.dataset.note;
  if (user) {
    const url = new URL(location.href);
    url.searchParams.set('sound', btn.dataset.id);
    url.hash = location.pathname.endsWith('play.html') ? '' : '#play'; // the home page embeds the synth at #play
    history.replaceState(null, '', url);
  }
  applyPreset(btn, user);
}

function applyPreset(btn, user) {
  if (!btn) return;
  stopExample();
  const p = JSON.parse(btn.dataset.params || '{}') || {};
  for (const spec of specs) {
    const v = spec.id in p ? p[spec.id] : spec.default;
    values[spec.id] = v;
    if (synth) synth.setParam(spec.id, v);
    sliders.get(spec.id)?.(v);
  }
  if (user) track('synth_sound', { sound: btn.dataset.id });
}

presets.forEach((b) => b.addEventListener('click', () => {
  selectPreset(b, true);
  ensureAudio().catch(() => {});
}));
const wanted = new URLSearchParams(location.search).get('sound');
selectPreset(presets.find((b) => b.dataset.id === wanted) || presets[0], false);
if (wanted && presets.some((b) => b.dataset.id === wanted)) current.scrollIntoView({ block: 'center' });

// On the home page each audio example loads its sound here, without leaving the page.
document.querySelectorAll('a.live[data-sound]').forEach((a) => a.addEventListener('click', (e) => {
  const btn = presets.find((b) => b.dataset.id === a.dataset.sound);
  if (!btn) return;
  e.preventDefault();
  selectPreset(btn, true);
  ensureAudio().catch(() => {});
  root.scrollIntoView({ behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth', block: 'start' });
}));

$('reset').addEventListener('click', () => applyPreset(current, false));

// --- the example phrase of each sound, played live ------------------------
function stopExample() {
  if (!example || !synth) return;
  clearTimeout(example.timer);
  example = null;
  synth.cancelScheduled();
  synth.allNotesOff();
  $('example').textContent = root.dataset.example;
}

$('example').addEventListener('click', async () => {
  if (example) { stopExample(); return; }
  const s = await ensureAudio();
  const id = current.dataset.id;
  const data = await (await fetch(`${base}examples/${id}.json`)).json();
  stopExample();
  const t0 = ctx.currentTime + 0.12;
  let end = 0;
  s.schedule(data.events.flatMap(([t, note, vel, dur]) => {
    end = Math.max(end, t + dur);
    return [{ kind: 'on', note, velocity: vel, time: t0 + t }, { kind: 'off', note, time: t0 + t + dur }];
  }));
  example = { timer: setTimeout(() => { example = null; $('example').textContent = root.dataset.example; }, (end + 0.2) * 1000) };
  $('example').textContent = root.dataset.stop;
  track('synth_example', { sound: id });
});

// --- keyboard -------------------------------------------------------------
const WHITE = [0, 2, 4, 5, 7, 9, 11];
const keysEl = $('keys');
const keyEls = new Map();

function buildKeys() {
  keysEl.querySelectorAll('.key').forEach((k) => k.remove());
  keyEls.clear();
  const octaves = keysEl.clientWidth < 560 ? 1 : 2;
  const first = 12 * (octave + 1), last = first + 12 * octaves;
  const whites = [];
  for (let n = first; n <= last; n++) if (WHITE.includes(n % 12)) whites.push(n);
  const w = 100 / whites.length;
  for (let n = first; n <= last; n++) {
    const white = WHITE.includes(n % 12);
    const wi = whites.filter((x) => x < n).length;
    const el = document.createElement('div');
    el.className = `key ${white ? 'white' : 'black'}`;
    el.style.left = `${white ? wi * w : wi * w - w * 0.32}%`;
    el.style.width = `${white ? w : w * 0.64}%`;
    if (n % 12 === 0) el.innerHTML = `<span>C${n / 12 - 1}</span>`;
    el.dataset.note = n;
    keysEl.appendChild(el);
    keyEls.set(n, el);
  }
  $('oct').textContent = octave;
}
function setOctave(o) {
  octave = Math.min(7, Math.max(1, o));
  buildKeys();
}
$('oct-down').addEventListener('click', () => setOctave(octave - 1));
$('oct-up').addEventListener('click', () => setOctave(octave + 1));
let lastWidth = 0;
new ResizeObserver(() => { if (keysEl.clientWidth !== lastWidth) { lastWidth = keysEl.clientWidth; buildKeys(); } }).observe(keysEl);

$('start').addEventListener('click', () => ensureAudio().catch(() => {}));

function strike(note, velocity) {
  keyEls.get(note)?.classList.add('down');
  if (synth) synth.noteOn(note, velocity);
  else ensureAudio().then((s) => s.noteOn(note, velocity)).catch(() => {});
}
function lift(note) {
  keyEls.get(note)?.classList.remove('down');
  if (synth) synth.noteOff(note);
  else if (starting) starting.then((s) => s.noteOff(note)).catch(() => {});
}

// Lower on the key = louder, as on a real keyboard where you strike deeper.
function velocityAt(e, el) {
  const r = el.getBoundingClientRect();
  return 0.2 + 0.75 * Math.min(1, Math.max(0, (e.clientY - r.top) / r.height));
}
const pointers = new Map(); // pointerId -> note
function keyAt(e) {
  const el = document.elementFromPoint(e.clientX, e.clientY);
  return el && el.closest ? el.closest('.key') : null;
}
keysEl.addEventListener('pointerdown', (e) => {
  const el = e.target.closest('.key');
  if (!el) return;
  e.preventDefault();
  keysEl.setPointerCapture(e.pointerId);
  const note = Number(el.dataset.note);
  pointers.set(e.pointerId, note);
  strike(note, velocityAt(e, el));
});
keysEl.addEventListener('pointermove', (e) => {
  if (!pointers.has(e.pointerId)) return;
  const el = keyAt(e);
  const note = el ? Number(el.dataset.note) : null;
  const was = pointers.get(e.pointerId);
  if (note === was) return;
  lift(was);
  pointers.set(e.pointerId, note);
  if (note !== null) strike(note, velocityAt(e, el));
}); // slide across the keys: a glissando
const up = (e) => {
  if (!pointers.has(e.pointerId)) return;
  const note = pointers.get(e.pointerId);
  pointers.delete(e.pointerId);
  if (note !== null) lift(note);
};
keysEl.addEventListener('pointerup', up);
keysEl.addEventListener('pointercancel', up);

// --- sustain pedal: hold the button, or the space bar ---------------------
const pedalEl = $('pedal');
let pedalDown = false;
function pedal(down) {
  if (down === pedalDown) return;
  pedalDown = down;
  pedalEl.setAttribute('aria-pressed', String(down));
  if (synth) synth.sustain(down);
  else if (down) ensureAudio().then((s) => s.sustain(pedalDown)).catch(() => {});
}
pedalEl.addEventListener('pointerdown', (e) => { e.preventDefault(); pedalEl.setPointerCapture(e.pointerId); pedal(true); });
pedalEl.addEventListener('pointerup', () => pedal(false));
pedalEl.addEventListener('pointercancel', () => pedal(false));
pedalEl.addEventListener('keydown', (e) => { if (e.key === 'Enter') pedal(!pedalDown); }); // keyboard users: Enter toggles

const QWERTY = 'awsedftgyhujk';
const held = new Map(); // key -> note
window.addEventListener('keydown', (e) => {
  if (e.key === ' ' && !['INPUT', 'TEXTAREA', 'SELECT', 'BUTTON', 'A'].includes(e.target.tagName)) { e.preventDefault(); if (!e.repeat) pedal(true); return; }
  if (e.repeat || e.metaKey || e.ctrlKey || e.altKey || /INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) return;
  const k = e.key.toLowerCase();
  if (k === 'z') { setOctave(octave - 1); return; }
  if (k === 'x') { setOctave(octave + 1); return; }
  const i = QWERTY.indexOf(k);
  if (i < 0 || held.has(k)) return;
  const note = 12 * (octave + 1) + i;
  held.set(k, note);
  strike(note, 0.65);
});
window.addEventListener('keyup', (e) => {
  if (e.key === ' ') { pedal(false); return; }
  const k = e.key.toLowerCase();
  if (!held.has(k)) return;
  lift(held.get(k));
  held.delete(k);
});
window.addEventListener('blur', () => { held.forEach((n) => lift(n)); held.clear(); pedal(false); });

// --- controls, generated from the engine's parameter table -----------------
const toSlider = (p, v) => p.log ? Math.log(v / p.min) / Math.log(p.max / p.min) : (v - p.min) / (p.max - p.min);
const fromSlider = (p, x) => p.log ? p.min * Math.pow(p.max / p.min, x) : p.min + x * (p.max - p.min);
const fmt = (p, v) => {
  const n = Math.abs(v) >= 10 ? v.toFixed(1) : v.toFixed(2);
  const local = document.documentElement.lang === 'it' ? n.replace('.', ',') : n;
  return p.unit ? `${local} ${p.unit}` : local;
};

function buildControls() {
  const box = $('controls');
  box.innerHTML = '';
  for (const p of specs) {
    const wrap = document.createElement('label');
    wrap.className = 'control';
    const name = document.createElement('span');
    name.textContent = p.name;
    const out = document.createElement('output');
    const input = document.createElement('input');
    Object.assign(input, { type: 'range', min: 0, max: 1, step: 0.001 });
    wrap.append(name, out, input);
    const show = (v) => { input.value = toSlider(p, v); out.textContent = fmt(p, v); };
    input.addEventListener('input', () => {
      const v = fromSlider(p, Number(input.value));
      values[p.id] = v;
      if (synth) synth.setParam(p.id, v);
      out.textContent = fmt(p, v);
    });
    show(values[p.id] ?? p.default);
    sliders.set(p.id, show);
    box.appendChild(wrap);
  }
}
