// The page: the two manuals, the pedals, the drawbars, the knobs and the rotors, around the OrganEngine of organ-processor.js.
// The controls, their ranges and their first places come from the Faust programs.
import { demo } from "./demo.js";
import { HOST, MANUALS } from "./organ-engine.js";
import { controlKey, uiItems } from "./faust-wasm-dsp.js";
import { PROGRAMS } from "./programs.js";

const $ = (id) => document.getElementById(id);
const json = (name) => fetch(`wasm/${name}.json`).then((r) => r.json());
const described = await Promise.all([json("console"), json("amplifier")]);
let context, node, playing = false, peak = 0, turns = [0, 0], before = [0, 0];
const send = (...messages) => node?.port.postMessage(messages);

// ---- The controls: what the programs say of each, its value, and what shows it
const items = {}, settings = { ...HOST }, first = { ...HOST }, shown = {};
for (const item of described.flatMap((d) => uiItems(d.ui))) {
  const path = controlKey(item.address), name = path.split("/").at(-1).replaceAll("_", " "), meta = Object.assign({}, ...(item.meta ?? []));
  if (path.startsWith("Keys/") || item.type.endsWith("bargraph")) continue;
  const menu = [...(meta.style ?? "").matchAll(/'([^']*)':([\d.]+)/g)].map(([, label, value]) => [label, Number(value)]);
  items[name] = { path, menu, unit: meta.unit ?? "", min: item.min ?? 0, max: item.max ?? 1, step: item.step ?? 1 };
  settings[name] = first[name] = item.init ?? 0;
}
Object.assign(items, { Volume: { unit: "dB", min: -24, max: 12, step: 0.1 } });
/** Moves a control from the page. */
function apply(name, value) { show(name, value); send(["set", name, value]); }
/** Shows a value, that the page or the engine changed. */
function show(name, value) { settings[name] = value; for (const f of shown[name] ?? []) f(value); }
function watch(name, f) { (shown[name] ??= []).push(f); f(settings[name]); }

function make(tag, attributes = {}, ...children) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(attributes)) e.setAttribute(k, v);
  e.append(...children);
  return e;
}
/** What a slider of the page does with the mouse, the wheel and the arrows; `travel` in pixels for its whole range, down when it is negative. */
function slider(e, name, travel) {
  const { min, max, step } = items[name], span = max - min;
  const set = (x) => { const value = Number(Math.min(max, Math.max(min, min + Math.round((x - min) / step) * step)).toFixed(6)); if (value !== settings[name]) apply(name, value); };
  let from = null;
  e.addEventListener("pointerdown", (p) => { e.setPointerCapture(p.pointerId); from = [p.clientY, settings[name]]; });
  e.addEventListener("pointermove", (p) => { if (from) set(from[1] + ((from[0] - p.clientY) * span) / (travel * (p.shiftKey ? 5 : 1))); });
  for (const stop of ["pointerup", "pointercancel"]) e.addEventListener(stop, () => { from = null; });
  e.addEventListener("dblclick", () => apply(name, first[name]));
  e.addEventListener("wheel", (w) => { w.preventDefault(); set(settings[name] - Math.sign(w.deltaY * travel) * Math.max(step, span / 100)); }, { passive: false });
  e.addEventListener("keydown", (k) => {
    const big = Math.max(step, span / 100), move = { ArrowUp: big, ArrowRight: big, ArrowDown: -big, ArrowLeft: -big, PageUp: span / 10, PageDown: -span / 10, Home: -span, End: span }[k.key];
    if (move) { k.preventDefault(); k.stopPropagation(); set(settings[name] + move); }
  });
}
function arc(a, b) { // the part of the ring of a knob between a and b, from 0 to 1
  const p = (x) => { const r = ((-225 + 270 * x) * Math.PI) / 180; return `${(25 * Math.cos(r)).toFixed(2)} ${(25 * Math.sin(r)).toFixed(2)}`; };
  return `M${p(a)}A25 25 0 ${270 * (b - a) > 180 ? 1 : 0} 1 ${p(b)}`;
}
const PERCENT = ["Swell", "Reverb"];
function written(name, x) {
  const { unit, step } = items[name];
  if (PERCENT.includes(name)) return `${Math.round(100 * x)} %`;
  return `${x.toFixed(step >= 1 ? 0 : Math.abs(x) >= 100 ? 0 : Math.abs(x) >= 10 ? Math.min(1, -Math.floor(Math.log10(step))) : Math.min(3, -Math.floor(Math.log10(step))))}${unit && ` ${unit}`}`;
}
function knob(name, label = name) {
  const { min, max } = items[name], zero = (Math.min(max, Math.max(min, 0)) - min) / (max - min);
  const e = make("div", { class: "knob", tabindex: 0, role: "slider", "aria-label": label, "aria-valuemin": min, "aria-valuemax": max });
  e.innerHTML = `<svg viewBox="-30 -30 60 60" aria-hidden="true"><path class="track" d="${arc(0, 1)}"/><path class="value"/><circle class="cap" r="19"/><line class="mark" y1="-8" y2="-16"/></svg><b>${label}</b><output></output>`;
  slider(e, name, 160);
  watch(name, (value) => {
    const at = (value - min) / (max - min);
    e.querySelector(".value").setAttribute("d", arc(Math.min(zero, at), Math.max(zero, at)));
    e.querySelector(".mark").setAttribute("transform", `rotate(${-135 + 270 * at})`);
    e.querySelector("output").textContent = written(name, value);
    e.setAttribute("aria-valuenow", value);
    e.setAttribute("aria-valuetext", written(name, value));
  });
  return e;
}
/** Buttons, one of which is down. `values` are what each one gives to all the controls of `names`. */
function choice(e, names, labels, values = labels.map((_, i) => i)) {
  const buttons = labels.map((label, i) => {
    const b = make("button", { role: "radio" }, label);
    b.addEventListener("click", () => names.forEach((name) => apply(name, values[i])));
    return b;
  });
  e.addEventListener("keydown", (k) => {
    const move = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[k.key], at = buttons.indexOf(document.activeElement);
    if (move && at >= 0) { k.preventDefault(); k.stopPropagation(); const b = buttons[(at + move + buttons.length) % buttons.length]; b.click(); b.focus(); }
  });
  e.append(...buttons);
  watch(names[0], (value) => buttons.forEach((b, i) => { const on = values[i] === value; b.setAttribute("aria-checked", on); b.tabIndex = on ? 0 : -1; }));
  return e;
}
/** A tab that is up or down. `labels`: when it is up, when it is down. */
function toggle(name, off, on = off) {
  const b = make("button");
  b.addEventListener("click", () => apply(name, 1 - settings[name]));
  watch(name, (value) => { b.textContent = value ? on : off; b.setAttribute("aria-pressed", value > 0); });
  return b;
}

// ---- The console
const FEET = ["16′", "5⅓′", "8′", "4′", "2⅔′", "2′", "1⅗′", "1⅓′", "1′"], COLORS = ["brown", "brown", "white", "white", "black", "white", "black", "black", "white"];
for (const manual of ["Upper", "Pedal", "Lower"]) {
  const set = make("fieldset", {}, make("legend", {}, manual === "Pedal" ? "Pedals" : `${manual} manual`));
  FEET.forEach((feet, b) => {
    const name = `${manual} ${b + 1}`, cap = make("i"), e = make("div", { class: `bar ${COLORS[b]}`, tabindex: 0, role: "slider", "aria-label": `${manual} ${feet}`, "aria-valuemin": 0, "aria-valuemax": 8 }, cap, make("small", {}, feet));
    slider(e, name, -72);
    watch(name, (value) => { e.style.setProperty("--out", value); cap.textContent = value; e.setAttribute("aria-valuenow", value); });
    set.append(e);
  });
  $("bars").append(set);
}
choice($("speed"), ["Horn", "Drum"], ["Stop", "Slow", "Fast"]);
$("percussion").append(toggle("Percussion", "Off", "On"), toggle("Soft", "Normal", "Soft"), toggle("Fast", "Slow", "Fast"), toggle("Second", "Third", "Second"));
$("vibrato").append(toggle("Vibrato Upper", "Upper"), toggle("Vibrato Lower", "Lower"), choice(make("div", { class: "choice", role: "radiogroup", "aria-label": "Vibrato and chorus" }), ["Vibrato"], ["V1", "C1", "V2", "C2", "V3", "C3"]));
$("amplifier").append(knob("Swell"), toggle("Overdrive", "Overdrive"), knob("Character"), knob("Reverb"), knob("Volume"));
for (const [id, name] of [["split", "Split"], ["transpose", "Transpose"]]) {
  $(id).addEventListener("change", () => { panic(); apply(name, Math.max(-24, Math.min(24, Math.round(Number($(id).value) || 0)))); });
  watch(name, (value) => { $(id).value = value; });
}

// ---- The programs
const GROUPS = [["Registrations", [[1, 26], [100, 110]]], ["Upper manual", [[82, 99]]], ["Lower manual", [[64, 81]]], ["Pedals", [[61, 63]]], ["Settings", [[27, 60]]]];
const order = [];
for (const [label, ranges] of GROUPS) {
  const group = make("optgroup", { label });
  for (const [from, to] of ranges) for (let p = from; p <= to; p += 1) { order.push(p); group.append(make("option", { value: p }, `${p}  ${PROGRAMS[p - 1][0]}`)); }
  $("program").append(group);
}
function program(p) {
  $("program").value = p;
  if (PROGRAMS[p - 1]) for (const [name, value] of Object.entries(PROGRAMS[p - 1][1])) apply(name, value < 0 ? Math.floor(9 * Math.random()) : value);
}
$("program").addEventListener("change", () => program(Number($("program").value)));
for (const [id, move] of [["previous", -1], ["next", 1]]) $(id).addEventListener("click", () => {
  const at = order.indexOf(Number($("program").value));
  program(order[(at < 0 ? (move > 0 ? 0 : -1) : at + move) + (at + move < 0 ? order.length : 0)] ?? order[0]);
});

// ---- Inside the instrument: a tab for each part, in the order of the programs
const parts = new Map(), FILTERS = [["Filter 1", "Drum"], ["Filter 2", "Horn A"], ["Filter 3", "Horn B"]];
for (const [name, { path }] of Object.entries(items)) if (path?.startsWith("Setup/")) { const part = path.split("/")[1]; parts.set(part, [...(parts.get(part) ?? []), name]); }
let opened = null;
for (const [part, names] of parts) {
  const tab = make("button", { role: "tab" }, part), panel = names.map((name) => {
    const label = FILTERS.reduce((text, [a, b]) => text.replace(a, b), name), { menu } = items[name];
    if (!menu.length) return knob(name, label);
    const select = make("select", {}, ...menu.map(([text, value]) => make("option", { value }, text)));
    select.addEventListener("change", () => apply(name, Number(select.value)));
    watch(name, (value) => { select.value = value; });
    return make("label", {}, label, select);
  });
  tab.addEventListener("click", () => {
    opened?.setAttribute("aria-selected", false);
    (opened = tab).setAttribute("aria-selected", true);
    $("setup-knobs").replaceChildren(...panel);
  });
  $("setup-tabs").append(tab);
}
$("setup-tabs").firstElementChild.click();

// ---- The keyboards
const isBlack = (n) => [1, 3, 6, 8, 10].includes(n % 12), whites = (n) => Math.floor(n / 12) * 7 + [0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6][n % 12]; // white keys below
const keys = ["upper", "lower", "pedals"].map((id, channel) => {
  const [, count, from] = MANUALS[channel], w = 100 / (whites(from + count - 1) + 1 - whites(from));
  const made = Array.from({ length: count }, (_, k) => {
    const n = from + k, x = (whites(n) - whites(from)) * w, e = make("i", isBlack(n) ? { class: "black" } : {});
    e.note = [channel, n];
    e.style.left = `${isBlack(n) ? x - 0.3 * w : x}%`;
    e.style.width = `${isBlack(n) ? 0.6 * w : w}%`;
    return e;
  });
  $(id).append(...made);
  const pointers = new Map();
  const move = (e) => {
    const key = document.elementFromPoint(e.clientX, e.clientY)?.note, was = pointers.get(e.pointerId);
    if (key === was) return;
    if (was) send(["noteOff", ...was]);
    if (key) send(["noteOn", ...key]);
    pointers.set(e.pointerId, key);
  };
  $(id).addEventListener("pointerdown", async (e) => {
    e.preventDefault();
    if (!node) { await start(); return; }
    $(id).setPointerCapture(e.pointerId);
    move(e);
  });
  $(id).addEventListener("pointermove", (e) => { if (pointers.has(e.pointerId)) move(e); });
  for (const stop of ["pointerup", "pointercancel"]) $(id).addEventListener(stop, (e) => { const key = pointers.get(e.pointerId); if (key) send(["noteOff", ...key]); pointers.delete(e.pointerId); });
  return made;
});

// ---- The speaker from above: the horn and its counterweight, the drum and its mouth, between the microphones
const canvas = $("rotors"), pen = canvas.getContext("2d");
function drawRotors() {
  const ratio = devicePixelRatio || 1, width = canvas.clientWidth, height = canvas.clientHeight, r = Math.min(height * 0.36, width * 0.155);
  if (canvas.width !== Math.round(width * ratio) || canvas.height !== Math.round(height * ratio)) { canvas.width = Math.round(width * ratio); canvas.height = Math.round(height * ratio); }
  pen.setTransform(ratio, 0, 0, ratio, 0, 0);
  pen.clearRect(0, 0, width, height);
  [0.255, 0.745].forEach((at, i) => {
    const x = width * at, y = height * 0.47, moved = (turns[i] - before[i] + 1) % 1, ghosts = 1 + Math.min(9, Math.round(moved * 40));
    pen.beginPath();
    pen.arc(x, y, r * 1.16, 0, 2 * Math.PI);
    pen.fillStyle = "#0f0b08";
    pen.fill();
    pen.strokeStyle = "#513b29";
    pen.stroke();
    for (const side of [-1, 1]) { pen.beginPath(); pen.arc(x + side * r * 1.36, y, 3.5, 0, 2 * Math.PI); pen.fillStyle = "#8d7a62"; pen.fill(); }
    for (let g = ghosts; g > 0; g -= 1) {                  // what the eye keeps of a rotor that turns
      pen.save();
      pen.translate(x, y);
      pen.rotate(2 * Math.PI * (turns[i] - (moved * (g - 1)) / ghosts));
      pen.globalAlpha = g === 1 ? (ghosts > 2 ? 0.55 : 1) : 0.7 / ghosts;
      if (i === 0) {
        pen.beginPath();
        pen.moveTo(-r * 0.12, -r * 0.1); pen.quadraticCurveTo(r * 0.55, -r * 0.14, r, -r * 0.42); pen.lineTo(r, r * 0.42); pen.quadraticCurveTo(r * 0.55, r * 0.14, -r * 0.12, r * 0.1);
        pen.fillStyle = "#c8a566"; pen.fill();
        pen.beginPath(); pen.ellipse(r, 0, r * 0.09, r * 0.42, 0, 0, 2 * Math.PI); pen.fillStyle = "#e39b2e"; pen.fill();
        pen.fillStyle = "#6d533b"; pen.fillRect(-r * 0.95, -r * 0.09, r * 0.85, r * 0.18);
      } else {
        pen.beginPath(); pen.arc(0, 0, r, 0.62, 2 * Math.PI - 0.62); pen.lineTo(r * 0.12, 0); pen.closePath();
        pen.fillStyle = "#7b4a2b"; pen.fill();
        pen.beginPath(); pen.arc(0, 0, r * 0.97, -0.62, 0.62); pen.strokeStyle = "#e39b2e"; pen.lineWidth = 4; pen.stroke(); pen.lineWidth = 1;
      }
      pen.restore();
    }
    pen.beginPath(); pen.arc(x, y, r * 0.13, 0, 2 * Math.PI); pen.fillStyle = "#17120e"; pen.fill();
    pen.fillStyle = "#ab967c"; pen.font = "12px system-ui, sans-serif"; pen.textAlign = "center"; pen.fillText(["Horn", "Drum"][i], x, height - 12);
  });
  pen.fillStyle = peak > 0.98 ? "#ff5a3c" : "#e39b2e";
  pen.fillRect(0, height - 3, Math.max(0, Math.min(1, 1 + (20 * Math.log10(peak + 1e-9)) / 60)) * width, 3); // the level of the output, over 60 dB
}

// ---- Sound
// All the clicks made while it loads wait for the same engine.
let loading;
async function load() {
  context = new AudioContext({ latencyHint: "interactive" });
  context.onstatechange = status;
  $("status").textContent = "Loading…";
  const compile = async (name, about) => ({ module: await WebAssembly.compile(await (await fetch(`wasm/${name}.wasm`)).arrayBuffer()), json: about });
  const [console_, amplifier] = await Promise.all([compile("console", described[0]), compile("amplifier", described[1]), context.audioWorklet.addModule("organ-processor.js")]);
  node = new AudioWorkletNode(context, "tonewheel", { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { compiled: { console: console_, amplifier } } });
  node.onprocessorerror = () => { $("status").textContent = "The audio engine stopped: reload the page"; };
  node.port.onmessage = ({ data }) => telemetry(data);
  send(...Object.entries(settings).map(([name, x]) => ["set", name, x]));
  node.connect(context.destination);
}
async function start() {
  await (loading ??= load());
  await context.resume();
  status();
}
function status() {
  const on = context?.state === "running" && node;
  $("audio").textContent = on ? "Audio on" : "Start audio";
  $("audio").classList.toggle("lit", !on);
  $("status").textContent = on ? `${context.sampleRate / 1000} kHz` : "Audio is off";
}
function telemetry(t) {
  ({ peak } = t);
  before = turns;
  turns = t.turns;
  playing = t.demo;
  $("demo").setAttribute("aria-pressed", playing);
  for (const [name, value] of t.changes) show(name, value);
  t.down.forEach((down, c) => down.forEach((on, k) => keys[c][k].classList.toggle("down", on)));
  requestAnimationFrame(drawRotors);
}

// ---- Buttons
$("audio").addEventListener("click", () => (context?.state === "running" ? context.suspend() : start()));
$("demo").addEventListener("click", async () => { if (playing) send(["demo", null]); else { await start(); send(["demo", demo()]); } });
$("reset").addEventListener("click", () => { $("program").value = 0; for (const [name, value] of Object.entries(first)) if (value !== settings[name]) apply(name, value); });
function panic() { held.clear(); send(["demo", null], ["allOff"]); }
$("panic").addEventListener("click", panic);

// By position, so that AZERTY and QWERTY play the same keys
const ROWS = [["KeyQ", "Digit2", "KeyW", "Digit3", "KeyE", "KeyR", "Digit5", "KeyT", "Digit6", "KeyY", "Digit7", "KeyU", "KeyI", "Digit9", "KeyO", "Digit0", "KeyP"],
  ["KeyZ", "KeyS", "KeyX", "KeyD", "KeyC", "KeyV", "KeyG", "KeyB", "KeyH", "KeyN", "KeyJ", "KeyM", "Comma", "KeyL", "Period", "Semicolon", "Slash"]];
const held = new Map(), octaves = [5, 4];
addEventListener("click", (e) => { if (e.detail) e.target.closest("button")?.blur(); }); // the space bar is for the rotors, not for the last button clicked
addEventListener("keydown", (e) => {
  if (e.metaKey || e.ctrlKey || e.altKey || e.target.matches("select, input")) return;
  if (e.code === "Escape") panic();
  if (e.code === "Space" && !e.target.matches("button, summary")) { e.preventDefault(); if (!e.repeat) for (const name of ["Horn", "Drum"]) apply(name, settings[name] === 1 ? 2 : 1); return; }
  if (e.repeat) return;
  const move = { ArrowLeft: -1, ArrowRight: 1 }[e.code];
  if (move && octaves[1] + move >= 3 && octaves[0] + move <= 7) octaves.forEach((_, i) => { octaves[i] += move; });
  ROWS.forEach((row, channel) => {
    const k = row.indexOf(e.code);
    if (k < 0 || held.has(e.code)) return;
    const note = [channel, 12 * octaves[channel] + k];
    held.set(e.code, note);
    send(["noteOn", ...note]);
  });
});
addEventListener("keyup", (e) => { const note = held.get(e.code); if (note) { held.delete(e.code); send(["noteOff", ...note]); } });
addEventListener("blur", () => { held.forEach((note) => send(["noteOff", ...note])); held.clear(); });

let access = null;
$("midi").addEventListener("click", async () => {
  if (!navigator.requestMIDIAccess) { $("status").textContent = "This browser has no MIDI input: use Chrome, Edge or Firefox"; return; }
  try {
    access ??= await navigator.requestMIDIAccess();
  } catch (e) { $("status").textContent = `MIDI refused by the browser: ${e.message}`; return; }
  await start();
  access.onstatechange = listen;
  listen();
});
function listen() {
  const inputs = [...access.inputs.values()].filter((input) => input.state === "connected");
  for (const input of inputs) input.onmidimessage = ({ data: [state, a = 0, b = 0] }) => {
    if ((state & 0xf0) === 0xc0) $("program").value = PROGRAMS[a] ? a + 1 : $("program").value;
    send(["midi", state, a, b]);
  };
  $("midi").textContent = `MIDI: ${inputs.length || "no"} input${inputs.length > 1 ? "s" : ""}`;
  $("midi").title = inputs.map((input) => input.name).join(", ") || "Plug in a MIDI keyboard: it will be found";
  $("midi").setAttribute("aria-pressed", inputs.length > 0);
}

drawRotors();
addEventListener("resize", drawRotors);
