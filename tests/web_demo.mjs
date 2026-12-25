// The demo of the page, and each of its programs under a chord: they must sound, stay under full scale and end in silence.
import fs from "node:fs";
import { OrganEngine } from "../web/organ-engine.js";
import { PROGRAMS } from "../web/programs.js";
import { demo } from "../web/demo.js";

const root = new URL("../web/wasm/", import.meta.url), RATE = 44100, BLOCK = 128;
const load = (name) => ({ module: new WebAssembly.Module(fs.readFileSync(new URL(`${name}.wasm`, root))), json: JSON.parse(fs.readFileSync(new URL(`${name}.json`, root))) });
const compiled = { console: load("console"), amplifier: load("amplifier") }, db = (x) => (20 * Math.log10(x + 1e-30)).toFixed(1);
let failed = 0;
function check(good, line) { failed += !good; console.log(`${good ? "ok  " : "FAIL"} ${line}`); }
function play(organ, seconds, each = () => {}) {
  const out = [new Float32Array(BLOCK), new Float32Array(BLOCK)];
  let peak = 0, energy = 0, last = 0;
  for (let f = 0; f < seconds * RATE; f += BLOCK) {
    each(f / RATE);
    organ.render(...out, BLOCK);
    last = 0;
    for (const side of out) for (const x of side) { peak = Math.max(peak, Math.abs(x)); energy += x * x; last = Math.max(last, Math.abs(x)); }
  }
  return { peak, last, rms: Math.sqrt(energy / (2 * seconds * RATE)) };
}

const organ = new OrganEngine(compiled, RATE, BLOCK), events = demo(), seconds = events.at(-1)[0] + 4;
let next = 0, notes = 0;
const t0 = performance.now();
const { peak, last, rms } = play(organ, seconds, (t) => {
  for (; next < events.length && events[next][0] <= t; next += 1) { const [, method, ...args] = events[next]; organ[method](...args); if (method === "noteOn") notes += 1; }
});
check(peak > 0.05 && peak < 1 && last < 1e-4, `the demo: ${seconds.toFixed(1)} s, ${notes} notes, peak ${db(peak)} dB, rms ${db(rms)} dB, end ${db(last)} dB, ${((performance.now() - t0) / seconds / 10).toFixed(0)} % of real time`);

organ.change("Swell", 1);               // the programs do not say it, and the demo ends with another one
const quiet = [];
let loudest = [0, ""];
PROGRAMS.forEach(([name], i) => {
  organ.program(i + 1);
  for (const [channel, note] of [[0, 60], [0, 64], [0, 67], [0, 72], [1, 48], [1, 55], [2, 36]]) organ.noteOn(channel, note);
  const level = play(organ, 0.15).peak;
  if (level < 0.01) quiet.push(name);
  if (level > loudest[0]) loudest = [level, name];
  organ.allOff();
  play(organ, 0.05);
});
check(quiet.length === 0 && loudest[0] < 1, `${PROGRAMS.length} programs, seven notes: the loudest is ${loudest[1]}, ${db(loudest[0])} dB; silent: ${quiet.join(", ") || "none"}`);
check(play(organ, 8).last < 1e-4 && organ.pressed.every((n) => n === 0), "silence and no key down at the end");
process.exit(failed);
