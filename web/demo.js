// The demo of the page: a slow blues written for it, with both manuals, the pedals, and the hands that change the registration.
// [time, method of OrganEngine, arguments...]
const BEAT = 60 / 88;
// The left hand on the lower manual, the four steps of the pedals, the right hand on the upper manual: [place, length, keys...]
// in thirds of a beat
const E9 = [52, 58, 62], F13 = [51, 57, 62], A7 = [49, 55, 60], D7 = [53, 57, 60], G13 = [53, 59, 64];
const BARS = [
  [E9, E9, [36, 40, 43, 45], [[0, 2, 72], [2, 1, 75], [3, 2, 76], [5, 1, 79], [6, 5, 82]]],
  [F13, F13, [41, 45, 48, 45], [[2, 1, 81], [3, 2, 79], [5, 1, 77], [6, 5, 75]]],
  [E9, E9, [36, 43, 40, 36], [[0, 2, 76], [2, 1, 79], [3, 2, 72], [5, 1, 70], [6, 3, 67], [11, 1, 70]]],
  [E9, E9, [36, 38, 39, 40], [[0, 8, 72], [9, 1, 67], [10, 1, 70], [11, 1, 72]]],
  [F13, F13, [41, 45, 48, 47], [[0, 11, 84], [3, 2, 75], [5, 1, 77], [6, 2, 78], [8, 1, 77], [9, 2, 75]]],
  [[51, 57, 60], [51, 57, 60], [42, 45, 48, 45], [[0, 11, 84], [3, 2, 75], [5, 1, 78], [6, 3, 81], [9, 3, 78]]],
  [E9, E9, [43, 40, 36, 43], [[0, 3, 79], [3, 2, 76], [5, 1, 72], [6, 5, 70]]],
  [A7, A7, [45, 43, 40, 37], [[0, 2, 69], [2, 1, 73], [3, 2, 76], [5, 1, 79], [6, 3, 82], [9, 2, 81], [11, 1, 79]]],
  [D7, D7, [38, 41, 45, 44], [[0, 3, 77], [3, 3, 81], [6, 3, 84], [9, 2, 81], [11, 1, 77]]],
  [G13, G13, [43, 41, 38, 35], [[0, 5, 77, 83, 88], [6, 3, 77, 83, 86], [9, 3, 77, 80, 83]]],
  [E9, A7, [36, 40, 45, 37], [[0, 5, 76, 82, 86], [6, 5, 73, 79, 84]]],
  [D7, G13, [38, 41, 43, 35], [[0, 5, 77, 81, 84], [6, 2, 77, 80, 83], [8, 1, 77, 80, 83], [9, 2, 77, 80, 83]]],
];
const bars = (manual, digits) => [...digits].map((d, b) => [`${manual} ${b + 1}`, Number(d)]);
const rotors = (speed) => [["Horn", speed], ["Drum", speed]];
// The hands on the knobs: [beat, [control, value]...]
const HANDS = [
  [0, ...bars("Upper", "888000000"), ...bars("Lower", "838000000"), ...bars("Pedal", "808000000"), ["Percussion", 1], ["Soft", 0], ["Fast", 1], ["Second", 0],
    ["Vibrato", 5], ["Vibrato Upper", 1], ["Vibrato Lower", 0], ["Overdrive", 0], ["Character", 0], ["Reverb", 0.1], ["Swell", 0.8], ["Split", 0], ["Transpose", 0], ...rotors(1)],
  [16, ...rotors(2)], [24, ...rotors(1)], [32, ["Upper 4", 3]], [34, ["Upper 4", 6], ["Upper 5", 2]],
  [36, ...bars("Upper", "888866668"), ["Percussion", 0], ["Overdrive", 1], ["Swell", 0.45], ...rotors(2)],
  // All the drawbars and nine keys are too much for the tube: the last chord goes without it
  [48, ...bars("Upper", "888888888"), ["Overdrive", 0], ["Swell", 0.35]], [52, ...rotors(1)],
];

export function demo() {
  const events = [], note = (channel, beat, length, key) => events.push([beat * BEAT, "noteOn", channel, key], [(beat + length) * BEAT, "noteOff", channel, key]);
  for (const [beat, ...changes] of HANDS) for (const change of changes) events.push([beat * BEAT, "change", ...change]);
  BARS.forEach(([first, second, steps, melody], bar) => {
    const t = 4 * bar;
    for (const key of first) note(1, t, 1.5, key);
    for (const key of first === second ? first : second) note(1, t + (first === second ? 5 / 3 : 2), first === second ? 1.6 : 1.7, key);
    steps.forEach((key, i) => note(2, t + i, 0.92, key));
    for (const [place, length, ...keys] of melody) for (const key of keys) note(0, t + place / 3, length / 3 - 0.04, key);
  });
  [72, 76, 79, 84, 88].forEach((key, i) => note(0, 48 + i / 9, 7.4 - i / 9, key));
  for (const key of [52, 57, 62]) note(1, 48, 7.4, key);
  note(2, 48, 7.4, 36);
  return events.sort((a, b) => a[0] - b[0] || (a[1] === "noteOff" ? -1 : 0) - (b[1] === "noteOff" ? -1 : 0));
}
