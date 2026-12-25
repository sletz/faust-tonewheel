// The organ around its two Faust programs, for the AudioWorklet and for Node: plugin/OrganHost.h in JavaScript. The keyboards
// close the keys of wasm/console, whose sound goes through wasm/amplifier.
import { FaustWasmDsp } from "./faust-wasm-dsp.js";
import { PROGRAMS } from "./programs.js";

export const MANUALS = [["u", 61, 36], ["l", 61, 36], ["p", 32, 24]];     // the upper one, the lower one, the pedals: their keys, from which note
export const KEYS = 154;
const FIRST = [0, 61, 122], BARS = ["Upper", "Lower", "Pedal"];
// What the keyboard of the upper manual plays: under the first note the pedals, an octave lower, then under the second one the
// lower manual. Not split, or upper and lower, or the three of them, or upper and pedals.
const SPLITS = [[0, 0], [0, 58], [48, 66], [54, 54]];
/** The controls that are not those of a Faust program, and their first values. */
export const HOST = { Split: 0, Transpose: 0, Volume: 0 };

export class OrganEngine {
  /** @param {{console, amplifier}} compiled {module, json} of each program */
  constructor(compiled, sampleRate, block = 128) {
    this.programs = [new FaustWasmDsp(compiled.console, sampleRate, block), new FaustWasmDsp(compiled.amplifier, sampleRate, block)];
    this.controls = new Map(); // the label of a control: its program, its place there
    this.values = { ...HOST };
    for (const dsp of this.programs) {
      for (const [address, index] of dsp.controls) {
        const name = address.split("/").at(-1).replaceAll("_", " ");
        this.controls.set(name, [dsp, index]);
        if (!address.startsWith("Keys/")) this.values[name] = dsp.exports.getParamValue(0, index);
      }
    }
    this.angles = ["Horn Angle", "Drum Angle"].map((name) => this.controls.get(name));
    this.buttons = MANUALS.flatMap(([letter, count]) => Array.from({ length: count }, (_, k) => this.controls.get(`${letter}${k}`)));
    this.pressed = new Uint8Array(KEYS);              // by how many notes
    this.held = Array.from({ length: 3 }, () => new Int16Array(128).fill(-1)); // the key of each note that is down
    this.changed = new Set();                         // the controls that MIDI or a program moved, for the interface
    this.gain = 1;
    this.peak = 0;
    this.random = 1;
  }

  /** A control, by its label. */
  set(name, value) {
    if (!(name in this.values)) throw new Error(`no control ${name}`);
    if (this.values[name] === value) return;
    this.values[name] = value;
    const control = this.controls.get(name);
    if (control) control[0].exports.setParamValue(0, control[1], value);
  }
  /** The same, from a note, a controller or a program: the interface has to follow. */
  change(name, value) { this.set(name, value); this.changed.add(name); }

  /** The key of a note, 0 to 153, or -1. @param {number} channel 0 for the upper manual, 1 for the lower one, 2 for the pedals */
  key(channel, note) {
    const [pedals, lower] = SPLITS[this.values.Split], split = channel === 0 && note < Math.max(pedals, lower);
    const manual = split ? (note < pedals ? 2 : 1) : channel;
    const k = note - (split && manual === 2 ? 12 : 0) + this.values.Transpose - MANUALS[manual][2];
    return k >= 0 && k < MANUALS[manual][1] ? FIRST[manual] + k : -1;
  }
  noteOn(channel, note, velocity = 100) {
    if (velocity <= 0) { this.noteOff(channel, note); return; }
    if (channel > 2 || this.held[channel][note] >= 0) return;
    const k = this.key(channel, note);
    if (k < 0) return;
    this.held[channel][note] = k;
    if ((this.pressed[k] += 1) === 1) this.press(k, 1);
  }
  noteOff(channel, note) {
    const k = channel > 2 ? -1 : this.held[channel][note];
    if (k < 0) return;
    this.held[channel][note] = -1;
    if ((this.pressed[k] -= 1) === 0) this.press(k, 0);
  }
  press(k, down) { const [dsp, index] = this.buttons[k]; dsp.exports.setParamValue(0, index, down); }
  allOff() { for (let c = 0; c < 3; c += 1) for (let n = 0; n < 128; n += 1) this.noteOff(c, n); }

  /** One of the programs, from 1 to 110: it changes some controls, and leaves the others where they are. */
  program(p) {
    if (!PROGRAMS[p - 1]) return;
    for (const [name, value] of Object.entries(PROGRAMS[p - 1][1])) this.change(name, value < 0 ? this.any(9) : value);
  }
  any(n) { this.random = (this.random * 48271) % 2147483647; return this.random % n; }

  /** The controllers of the original. The drawbars are out at 0, as the ones of most keyboards send them. */
  controller(channel, cc, value) {
    if (channel > 2) return;
    const on = value > 63 ? 1 : 0, rotors = (speed) => { this.change("Horn", speed); this.change("Drum", speed); };
    if (cc >= 70 && cc <= 78) this.change(`${BARS[channel]} ${cc - 69}`, Math.round(((127 - value) * 8) / 127));
    else if (cc === 7 || cc === 11) this.change("Swell", value / 127);
    else if (cc === 1) rotors([1, 0, 2][Math.floor(value / 43)]);
    else if (cc === 64) { if (on) rotors(this.values.Horn === 1 ? 2 : 1); }
    else if (cc === 65) this.change("Overdrive", on);
    else if (cc === 66 && channel > 0) this.change("Percussion", on);
    else if (cc === 120 || cc === 123) this.allOff();
    else if (channel > 0) return;
    else if (cc === 80) this.change("Percussion", on);
    else if (cc === 81) this.change("Soft", on);
    else if (cc === 82) this.change("Fast", on);
    else if (cc === 83) this.change("Second", on);
    else if (cc === 92) this.change("Vibrato", Math.floor(value / 23));
    else if (cc === 31) this.change("Vibrato Upper", on);
    else if (cc === 30) this.change("Vibrato Lower", on);
    else if (cc === 95) { this.change("Vibrato Upper", value >> 6); this.change("Vibrato Lower", (value >> 5) & 1); }
    else if (cc === 91) this.change("Reverb", value / 127);
    else if (cc === 93) this.change("Character", value);
  }
  /** A MIDI message. */
  midi(status, a, b) {
    const channel = status & 15;
    switch (status & 0xf0) {
      case 0x90: this.noteOn(channel, a, b); break;
      case 0x80: this.noteOff(channel, a); break;
      case 0xb0: this.controller(channel, a, b); break;
      case 0xc0: this.program(a + 1); break;
      default:
    }
  }

  /** Writes n frames, at most `block`, to `left` and `right`. */
  render(left, right, n) {
    const [organ, amplifier] = this.programs, goal = 10 ** (this.values.Volume / 20), step = (goal - this.gain) / n;
    organ.compute(n);
    amplifier.input(0).set(organ.output(0).subarray(0, n));
    amplifier.compute(n);
    const l = amplifier.output(0), r = amplifier.output(1);
    let { peak, gain } = this;
    for (let i = 0; i < n; i += 1) {
      gain += step;
      left[i] = l[i] * gain;
      right[i] = r[i] * gain;
      peak = Math.max(peak, Math.abs(left[i]), Math.abs(right[i]));
    }
    this.gain = goal;
    this.peak = peak;
  }
  /** The angles of the horn and of the drum, from 0 to 1. */
  turns() { return this.angles.map(([dsp, index]) => dsp.exports.getParamValue(0, index)); }
}
