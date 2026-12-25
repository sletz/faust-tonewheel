// AudioWorklet of the page: OrganEngine in the audio thread.
import { MANUALS, OrganEngine } from "./organ-engine.js";

registerProcessor("tonewheel", class extends AudioWorkletProcessor {
  constructor({ processorOptions: { compiled } }) {
    super();
    this.organ = new OrganEngine(compiled, sampleRate);
    this.wait = 0;
    this.score = null;
    this.port.onmessage = ({ data }) => {
      for (const [name, ...args] of data) {
        if (name === "demo") this.demo(args[0]);
        else this.organ[name](...args);
      }
    };
  }
  /** Plays [time, name of a method, its arguments...], sorted; null stops. */
  demo(events) {
    this.organ.allOff();
    this.score = events && { events, next: 0, time: 0 };
  }
  process(_, [out]) {
    const n = out[0].length, s = this.score;
    if (s) {
      while (s.next < s.events.length && s.events[s.next][0] <= s.time) {
        const [, name, ...args] = s.events[s.next];
        this.organ[name](...args);
        s.next += 1;
      }
      s.time += n / sampleRate;
      if (s.next === s.events.length) this.score = null;
    }
    this.organ.render(out[0], out[1] ?? out[0], n);
    if ((this.wait -= n) <= 0) {
      this.wait += sampleRate / 30;
      const { held, peak, changed, values } = this.organ;
      const down = MANUALS.map(([, count, from], c) => Array.from(held[c].subarray(from, from + count), (k) => k >= 0));
      this.port.postMessage({ down, peak, turns: this.organ.turns(), changes: [...changed].map((name) => [name, values[name]]), demo: this.score !== null });
      this.organ.peak = 0;
      changed.clear();
    }
    return true;
  }
});
