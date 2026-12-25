// The engine of the page against the JSFX, on a stretch of music with everything that a player does: notes on the three
// keyboards, their split, programs, and all the controllers.
//   node tests/web_parity.mjs events > build/events.txt      the arguments of tests/render_jsfx.cpp
//   node tests/web_parity.mjs compare build/jsfx.f64 [worst accepted, dB]
import fs from "node:fs";
import { OrganEngine } from "../web/organ-engine.js";

const RATE = 48000, BLOCK = 128, FRAMES = Math.floor((8 * RATE) / BLOCK) * BLOCK;
const events = [], at = (seconds) => Math.round((seconds * RATE) / BLOCK) * BLOCK;
const midi = (t, status, a, b = 0) => events.push([at(t), status, a, b]);
const play = (t, d, channel, ...notes) => notes.forEach((n, i) => { midi(t + 0.01 * i, 0x90 + channel, n, 90); midi(t + d, 0x80 + channel, n, 0); });
const cc = (t, channel, number, value) => midi(t, 0xb0 + channel, number, value);
const program = (t, p) => midi(t, 0xc0, p - 1);
// The controls move while no key is down: under a key, the drawbars, the overdrive and the reverberation of the original jump and
// those of the port slide, and a split of the original loses the key. Its scanner stops when no manual uses it: one always does here.
cc(0, 0, 95, 127); cc(0, 0, 91, 60);
play(0.3, 0.7, 0, 60, 64, 67); play(0.35, 0.6, 1, 48, 55); play(0.4, 0.5, 2, 24, 36);
program(1.2, 104); play(1.3, 0.4, 0, 72, 76); play(1.5, 0.1, 0, 79); play(1.8, 0.2, 0, 74);     // percussion, chorus
program(2.1, 108); program(2.11, 61); play(2.2, 0.5, 0, 55, 62, 71); play(2.3, 0.3, 2, 30);      // the rotors, brassy pedals
program(2.8, 58); play(2.9, 0.4, 0, 40, 47, 48, 60, 65, 66, 78); play(2.9, 0.4, 1, 60); play(2.9, 0.4, 2, 28);    // a split in three
program(3.4, 60); program(3.41, 57); play(3.5, 0.2, 0, 40, 57, 58); program(3.8, 60); play(3.9, 0.2, 0, 40, 60);
for (let i = 0; i < 9; i += 1) for (const [c, k] of [37, 53, 71].entries()) cc(4.2, c, 70 + i, (i * k) % 128);
play(4.3, 0.9, 0, 60, 67); play(4.3, 0.9, 1, 50); play(4.3, 0.9, 2, 26);
cc(4.5, 0, 11, 60); cc(4.6, 1, 7, 110); cc(4.7, 0, 1, 50); cc(4.8, 0, 64, 127); cc(5, 1, 64, 127);
for (const [number, value] of [[80, 127], [81, 127], [82, 0], [83, 127], [92, 30], [31, 0], [30, 127], [65, 127], [93, 40]]) cc(5.4, 0, number, value);
play(5.5, 0.6, 0, 60, 64); play(5.5, 0.6, 1, 52, 57);
cc(6.3, 0, 95, 70); cc(6.3, 1, 66, 0); cc(6.3, 0, 65, 0); cc(6.3, 0, 1, 127); program(6.3, 99);
play(6.4, 1.5, 0, 48, 52, 55, 60, 64, 72, 84, 96); play(6.4, 1.5, 1, 36, 43, 96); play(6.4, 1.5, 2, 24, 55);
cc(7.2, 0, 123, 0);
events.sort((a, b) => a[0] - b[0]);

const [what, file, worst = "-60"] = process.argv.slice(2);
if (what === "events") {
  console.log([RATE, FRAMES, ...events.map((e) => e.join(":"))].join(" "));
} else {
  const root = new URL("../web/wasm/", import.meta.url);
  const load = (name) => ({ module: new WebAssembly.Module(fs.readFileSync(new URL(`${name}.wasm`, root))), json: JSON.parse(fs.readFileSync(new URL(`${name}.json`, root))) });
  const organ = new OrganEngine({ console: load("console"), amplifier: load("amplifier") }, RATE, BLOCK);
  const bytes = fs.readFileSync(file), theirs = new Float64Array(bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.length));
  const out = [new Float64Array(BLOCK), new Float64Array(BLOCK)], START = RATE / 4;
  let next = 0, difference = 0, energy = 0, peak = 0, gap = 0, where = 0;
  const t0 = performance.now();
  for (let f = 0; f < FRAMES; f += BLOCK) {
    for (; next < events.length && events[next][0] <= f; next += 1) organ.midi(...events[next].slice(1));
    organ.render(...out, BLOCK);
    if (f >= START) for (let i = 0; i < 2 * BLOCK; i += 1) {
      const x = theirs[2 * f + i], d = Math.abs(x - out[i % 2][i >> 1]);
      difference += d * d; energy += x * x; peak = Math.max(peak, Math.abs(x));
      if (d > gap) { gap = d; where = f; }
    }
    if (process.env.EACH && f % 24000 < BLOCK) { console.log((f / RATE).toFixed(1), (10 * Math.log10(difference / energy)).toFixed(1)); difference = energy = 0; }
  }
  const time = (performance.now() - t0) / (FRAMES / RATE) / 10, db = 20 * Math.log10(gap / peak);
  console.log(`the page against the JSFX: worst difference ${db.toFixed(1)} dB under the peak, at ${(where / RATE).toFixed(2)} s (rms ${(10 * Math.log10(difference / energy)).toFixed(1)} dB), ${time.toFixed(0)} % of real time`);
  process.exit(db <= Number(worst) ? 0 : 1);
}
