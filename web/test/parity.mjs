// Parity: the Web build must sound like the native core. Renders the fixture
// with resonant.wasm and compares it to a WAV written by the native render CLI.
//
//   node web/test/parity.mjs build-web/web/dist/resonant.wasm native.wav [fixtures/phrase.json] [preset.json]
//
// Not bit-exact by design: the two builds use different libm (exp, pow, sin),
// so the check is on the size of the difference, not on equality.
import { readFileSync } from 'node:fs';
import { loadEngine, renderFixture } from './wasm-render.mjs';

const [wasmPath, wavPath, fixturePath = 'fixtures/phrase.json', presetPath] = process.argv.slice(2);
if (!wasmPath || !wavPath) {
  console.error('usage: node parity.mjs resonant.wasm native.wav [fixture.json] [preset.json]');
  process.exit(2);
}

function readWav24(path) {
  const b = readFileSync(path);
  const sr = b.readUInt32LE(24);
  let off = 12;
  while (b.toString('ascii', off, off + 4) !== 'data') off += 8 + b.readUInt32LE(off + 4);
  const frames = b.readUInt32LE(off + 4) / 6;
  const L = new Float32Array(frames), R = new Float32Array(frames);
  for (let i = 0, p = off + 8; i < frames; i++, p += 6) {
    L[i] = b.readIntLE(p, 3) / 8388607;
    R[i] = b.readIntLE(p + 3, 3) / 8388607;
  }
  return { sr, L, R };
}

const dB = (x) => 20 * Math.log10(Math.max(x, 1e-12));
const native = readWav24(wavPath);
const fixture = JSON.parse(readFileSync(fixturePath, 'utf8'));
const params = presetPath ? JSON.parse(readFileSync(presetPath, 'utf8')).params : {};
const web = renderFixture(loadEngine(wasmPath), fixture, native.sr, params);

if (web.L.length !== native.L.length) {
  console.error(`length differs: web ${web.L.length}, native ${native.L.length}`);
  process.exit(1);
}
let peak = 0, maxDiff = 0, sumDiff2 = 0, sumSig2 = 0, nonFinite = 0;
for (let i = 0; i < web.L.length; i++) {
  for (const [w, n] of [[web.L[i], native.L[i]], [web.R[i], native.R[i]]]) {
    if (!Number.isFinite(w)) nonFinite++;
    const q = Math.round(Math.min(1, Math.max(-1, w)) * 8388607) / 8388607; // same 24-bit rounding as the CLI
    const d = q - n;
    peak = Math.max(peak, Math.abs(n));
    maxDiff = Math.max(maxDiff, Math.abs(d));
    sumDiff2 += d * d;
    sumSig2 += n * n;
  }
}
const snr = 10 * Math.log10(sumSig2 / Math.max(sumDiff2, 1e-30));
console.log(`frames ${web.L.length} @ ${native.sr} Hz, native peak ${dB(peak).toFixed(1)} dBFS`);
console.log(`max |web - native| ${dB(maxDiff).toFixed(1)} dBFS, signal/difference ${snr.toFixed(1)} dB`);
// -90 dBFS is below the noise floor of a quiet room at any sane listening level.
const ok = nonFinite === 0 && dB(maxDiff) < -90;
console.log(ok ? 'parity: ok' : `parity: FAILED${nonFinite ? ` (${nonFinite} non-finite samples)` : ''}`);
process.exit(ok ? 0 : 1);
