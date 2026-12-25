// One key of the upper manual, with its number as a control: what faustcheck listens to for the pitch and the clicks.
import("stdfaust.lib");
tw = library("../dsp/tonewheel.lib");
key = hslider("key", 60, 36, 96, 1);
gate = button("gate");
process = tw.organ[
  down(m, k) = (m == 0) & (k == key - 36) & (gate > 0);
  drawbar(m, b) = (m == 0) * (b == 2) * hslider("Drawbar", 8, 0, 8, 1);
  swell = hslider("Swell", 1, 0, 1, 0.001);
  vibratoUpper = nentry("Vibrato", 0, 0, 1, 1);
  depth(n) = hslider("Depth", 9, 0, 12, 0.1);
  scannerRate = hslider("Rate", 7.25, 4, 22, 0.05);
  gears = nentry("Gears", 0, 0, 2, 1);
  attack = 3;
].sound;
