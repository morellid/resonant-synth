// Browser test of the Web build in headless Chromium (Playwright):
//  1. Offline: the AudioWorklet plays the whole fixture, scheduled through the
//     public JS API, and must match the same wasm driven directly in Node
//     sample for sample (checks the event queue and block splitting).
//  2. Real time: the demo page starts, plays a chord, holds the polyphony cap
//     under a 40-note burst, and goes silent on panic, with no page errors.
//
//   node web/test/browser.mjs build-web/web/dist [fixtures/phrase.json]   (fixtures/pedal.json checks the pedal too)
import { createServer } from 'node:http';
import { readFileSync, existsSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join, extname, resolve } from 'node:path';
import { loadEngine, renderFixture } from './wasm-render.mjs';

const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
const [distArg, fixturePath = 'fixtures/phrase.json'] = process.argv.slice(2);
const dist = resolve(distArg ?? 'build-web/web/dist');
const fixture = JSON.parse(readFileSync(fixturePath, 'utf8'));
const SR = 48000;

const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };
const server = createServer((req, res) => {
  const path = join(dist, decodeURIComponent(new URL(req.url, 'http://x').pathname));
  if (!path.startsWith(dist) || !existsSync(path)) { res.writeHead(404).end(); return; }
  const file = path.endsWith('/') ? join(path, 'index.html') : path;
  res.writeHead(200, { 'content-type': types[extname(file)] ?? 'application/octet-stream' }).end(readFileSync(file));
}).listen(0);
const base = `http://127.0.0.1:${server.address().port}/`;

let failed = false;
const check = (ok, what) => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${what}`); if (!ok) failed = true; };
const browser = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
try {
  const page = await browser.newPage();
  const errors = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
  await page.goto(base);

  // 1. Offline render through the worklet vs. the same wasm in Node.
  const b64 = await page.evaluate(async ({ fixture, SR }) => {
    const { createResonantSynth } = await import('./resonant-synth.js');
    let end = 0;
    for (const e of fixture.events) end = Math.max(end, e.t + (e.dur ?? 0));
    end += fixture.tail ?? 4;
    const ctx = new OfflineAudioContext(2, Math.floor(end * SR), SR);
    const synth = await createResonantSynth(ctx);
    synth.connect(ctx.destination);
    // Same order as the render CLI: on and off pairs; the worklet sorts offs first.
    synth.schedule(fixture.events.flatMap((e) => ('pedal' in e ? [{ kind: 'sustain', down: e.pedal, time: e.t }] : [
      { kind: 'on', note: e.note, velocity: e.vel, time: e.t },
      { kind: 'off', note: e.note, time: e.t + e.dur },
    ])));
    await synth.sync();
    const buf = await ctx.startRendering();
    const both = new Float32Array(buf.length * 2);
    both.set(buf.getChannelData(0), 0);
    both.set(buf.getChannelData(1), buf.length);
    let s = '';
    const bytes = new Uint8Array(both.buffer);
    for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
    return btoa(s);
  }, { fixture, SR });
  const raw = Buffer.from(b64, 'base64');
  const got = new Float32Array(raw.buffer, raw.byteOffset, raw.byteLength / 4);
  const ref = renderFixture(loadEngine(join(dist, 'resonant.wasm')), fixture, SR, {}, 128);
  const n = ref.L.length;
  let maxDiff = 0, firstDiff = -1, peak = 0;
  for (let i = 0; i < n; i++) {
    const d = Math.max(Math.abs(got[i] - ref.L[i]), Math.abs(got[n + i] - ref.R[i]));
    if (d > 0 && firstDiff < 0) firstDiff = i;
    maxDiff = Math.max(maxDiff, d);
    peak = Math.max(peak, Math.abs(got[i]));
  }
  check(got.length === 2 * n, `offline worklet render length ${got.length / 2} frames`);
  check(peak > 0.05, `offline worklet render is not silent (peak ${peak.toFixed(3)})`);
  check(maxDiff === 0, `worklet matches the wasm in Node sample for sample` +
    (maxDiff ? ` (max diff ${maxDiff}, first at frame ${firstDiff}, ${(firstDiff / SR).toFixed(3)} s)` : ''));

  // 2. Real-time smoke test on the demo page.
  await page.click('#start');
  await page.waitForFunction(() => document.getElementById('status').textContent.startsWith('running'), null, { timeout: 10000 });
  await page.click('#chord');
  await page.waitForTimeout(300);
  const chordVoices = await page.evaluate(() => document.getElementById('voices').textContent);
  check(/Voices: 5 \//.test(chordVoices), `chord sounds 5 voices (${chordVoices})`);
  await page.click('#stress');
  let maxSeen = 0;
  for (let i = 0; i < 20; i++) {
    await page.waitForTimeout(80);
    const m = (await page.evaluate(() => document.getElementById('voices').textContent)).match(/Voices: (\d+) \/ (\d+)/);
    if (m) maxSeen = Math.max(maxSeen, Number(m[1]));
  }
  check(maxSeen > 5 && maxSeen <= 16, `40-note burst stays within the cap (max ${maxSeen} / 16)`);
  await page.click('#panic');
  await page.waitForTimeout(200);
  const after = await page.evaluate(() => document.getElementById('voices').textContent);
  check(/Voices: 0 \//.test(after), `panic silences every voice (${after})`);
  check(errors.length === 0, `no page errors${errors.length ? ': ' + errors.join(' | ') : ''}`);
} finally {
  await browser.close();
  server.close();
}
process.exit(failed ? 1 : 0);
