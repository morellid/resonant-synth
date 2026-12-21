// Renders an event fixture through resonant.wasm in Node, with exactly the
// event logic of the render CLI (render/main.cpp): offs before ons at the same
// instant, events placed at floor(t * sr). Used by the parity and browser tests.
import { readFileSync } from 'node:fs';

export function loadEngine(wasmPath) {
  const ex = new WebAssembly.Instance(new WebAssembly.Module(readFileSync(wasmPath)), {}).exports;
  ex._initialize();
  return ex;
}

export function fixtureEvents(fixture) {
  const events = [];
  let end = 0;
  for (const e of fixture.events) {
    if ('pedal' in e) { // sustain pedal: down sorts like a note-on, up like a note-off
      events.push({ t: e.t, note: -1, vel: e.pedal ? 1 : 0 });
      end = Math.max(end, e.t);
      continue;
    }
    events.push({ t: e.t, note: e.note, vel: e.vel });
    events.push({ t: e.t + e.dur, note: e.note, vel: 0 });
    end = Math.max(end, e.t + e.dur);
  }
  events.sort((a, b) => a.t - b.t || ((a.vel === 0) - (b.vel === 0)) * -1);
  return { events, end: end + (fixture.tail ?? 4) };
}

// quantum: also split the render at every multiple of it, as an AudioWorklet
// does (128). The core's output depends very slightly (~-110 dBFS) on where its
// process() calls are split, so an exact comparison needs the same splits.
export function renderFixture(ex, fixture, sr, params = {}, quantum = 0) {
  ex.rs_prepare(sr, 16);
  const ids = new Map();
  for (let i = 0; i < ex.rs_param_count(); i++) {
    const mem = new Uint8Array(ex.memory.buffer);
    let p = ex.rs_param_id(i), s = '';
    while (mem[p]) s += String.fromCharCode(mem[p++]);
    ids.set(s, i);
  }
  for (const [id, v] of Object.entries(params)) ex.rs_set_param(ids.get(id), v);
  const { events, end } = fixtureEvents(fixture);
  const total = Math.floor(end * sr);
  const L = new Float32Array(total), R = new Float32Array(total);
  const max = ex.rs_max_block();
  const outL = new Float32Array(ex.memory.buffer, ex.rs_out_left(), max);
  const outR = new Float32Array(ex.memory.buffer, ex.rs_out_right(), max);
  let pos = 0;
  const renderTo = (to) => {
    while (pos < to) {
      let n = Math.min(max, to - pos);
      if (quantum) n = Math.min(n, quantum - (pos % quantum));
      ex.rs_process(n);
      L.set(outL.subarray(0, n), pos);
      R.set(outR.subarray(0, n), pos);
      pos += n;
    }
  };
  for (const ev of events) {
    renderTo(Math.min(total, Math.floor(ev.t * sr)));
    if (ev.note < 0) ex.rs_sustain(ev.vel > 0 ? 1 : 0);
    else if (ev.vel > 0) ex.rs_note_on(ev.note, ev.vel);
    else ex.rs_note_off(ev.note);
  }
  renderTo(total);
  return { L, R, end };
}
