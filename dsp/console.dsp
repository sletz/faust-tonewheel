declare name "Console";
declare author "Grame, after setBfree and its JSFX port by chmaha";
declare license "GPL-3.0-or-later";
declare version "0.5.0";

// The organ before its amplifier: its keys, its drawbars, its percussion and its vibrato. It is one program for all the keys.
// The upper manual is on the MIDI channel 1, the lower one on the channel 2, the pedals on the channel 3.
tw = library("tonewheel.lib");
ba = library("basics.lib");

key(m, k) = keys(m, k) with {
  keys(0, k) = button("h:[9]Keys[hidden:1]/u%k[midi:key %n 1]") with { n = k + 36; };
  keys(1, k) = button("h:[9]Keys[hidden:1]/l%k[midi:key %n 2]") with { n = k + 36; };
  keys(2, k) = button("h:[9]Keys[hidden:1]/p%k[midi:key %n 3]") with { n = k + 24; };
};

// The first drawbar is the 16', then 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3' and 1'
bar(0, b) = vslider("h:[0]Drawbars/h:[0]Upper/[%b]Upper %n", ba.take(n, (8, 0, 0, 8, 0, 0, 0, 0, 0)), 0, 8, 1) with { n = b + 1; };
bar(1, b) = vslider("h:[0]Drawbars/h:[1]Lower/[%b]Lower %n", ba.take(n, (7, 8, 7, 0, 0, 0, 0, 0, 0)), 0, 8, 1) with { n = b + 1; };
bar(2, b) = vslider("h:[0]Drawbars/h:[2]Pedal/[%b]Pedal %n", ba.take(n, (7, 0, 8, 0, 0, 0, 0, 0, 0)), 0, 8, 1) with { n = b + 1; };

stops(x) = hgroup("[1]Stops", x);
percussion(x) = stops(hgroup("[0]Percussion", x));
vibrato(x) = stops(hgroup("[1]Vibrato", x));
sound(x) = hgroup("[2]Sound", x);
setup(x) = tgroup("[3]Setup", x);
wheels(x) = setup(vgroup("[0]Wheels", x));
contacts(x) = setup(vgroup("[1]Contacts", x));
fading(x) = setup(vgroup("[2]Percussion", x));
scanning(x) = setup(vgroup("[3]Scanner", x));

process = tw.organ[
  down = key;
  drawbar = bar;
  percussion = percussion(checkbox("[0]Percussion"));
  soft = percussion(checkbox("[1]Soft"));
  fast = percussion(nentry("[2]Fast[style:menu{'Slow':0;'Fast':1}]", 1, 0, 1, 1));
  second = percussion(nentry("[3]Second[style:menu{'Third':0;'Second':1}]", 0, 0, 1, 1));
  vibrato = vibrato(nentry("[0]Vibrato[style:menu{'V1':0;'C1':1;'V2':2;'C2':3;'V3':4;'C3':5}]", 4, 0, 5, 1));
  vibratoUpper = vibrato(checkbox("[1]Vibrato Upper"));
  vibratoLower = vibrato(checkbox("[2]Vibrato Lower"));
  swell = sound(hslider("[0]Swell[midi:ctrl 11]", 1, 0, 1, 0.001));

  tuning = wheels(hslider("[0]Tuning[unit:Hz]", 440, 220, 880, 0.1));
  gears = wheels(nentry("[1]Gears[style:menu{'60 Hz':0;'50 Hz':1;'Equal':2}]", 0, 0, 2, 1));
  compartment = wheels(hslider("[2]Compartment", 0.01, 0, 1, 0.0001));
  strip = wheels(hslider("[3]Strip", 0.01, 0, 1, 0.0001));
  wiring = wheels(hslider("[4]Wiring", 0.01, 0, 1, 0.0001));
  attack = contacts(nentry("[0]Attack[style:menu{'Click':0;'Shelf':1;'Cosine':2;'Linear':3}]", 0, 0, 3, 1));
  click = contacts(hslider("[1]Click", 0.5, 0, 1, 0.01));
  clickShortest = contacts(hslider("[2]Click Shortest[unit:ms]", 0.363, 0, 2.6, 0.001));
  clickLongest = contacts(hslider("[3]Click Longest[unit:ms]", 1.814, 0, 2.6, 0.001));
  release = contacts(nentry("[4]Release[style:menu{'Click':0;'Shelf':1;'Cosine':2;'Linear':3}]", 3, 0, 3, 1));
  clickOff = contacts(hslider("[5]Click Off", 0.25, 0, 1, 0.01));
  fastDecay = fading(hslider("[0]Fast Decay[unit:s]", 0.3, 0.1, 10, 0.01));
  slowDecay = fading(hslider("[1]Slow Decay[unit:s]", 1.5, 0.1, 10, 0.01));
  normalLevel = fading(hslider("[2]Normal Level", 1, 0.01, 1, 0.0001));
  softLevel = fading(hslider("[3]Soft Level", 0.5012, 0.01, 1, 0.0001));
  percussionLevel = fading(hslider("[4]Percussion Level", 11, 0, 22, 0.01));
  scannerRate = scanning(hslider("[0]Scanner Rate[unit:Hz]", 7.25, 4, 22, 0.05));
  depth(n) = depths(n) with {
    depths(0) = scanning(hslider("[1]Depth 1", 3, 0, 12, 0.1));
    depths(1) = scanning(hslider("[2]Depth 2", 6, 0, 12, 0.1));
    depths(2) = scanning(hslider("[3]Depth 3", 9, 0, 12, 0.1));
  };
].sound;
