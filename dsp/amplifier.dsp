declare name "Amplifier";
declare author "Grame, after setBfree and its JSFX port by chmaha";
declare license "GPL-3.0-or-later";
declare version "0.5.0";

// What the organ goes through: the overdrive, the reverberation, and the rotary speaker.
tw = library("tonewheel.lib");
ba = library("basics.lib");
ma = library("maths.lib");

sound(x) = hgroup("[2]Sound", x);
setup(x) = tgroup("[3]Setup", x);
rotors(x) = setup(vgroup("[4]Rotors", x));
cabinet(x) = setup(vgroup("[5]Cabinet", x));
filters(x) = setup(vgroup("[6]Filters", x));
amplifier(x) = setup(vgroup("[7]Amplifier", x));

overdrive = tw.overdrive(sound(hslider("[2]Character", 0, 0, 127, 1)), amplifier(hslider("[0]Drive", 3.5675, 0.001, 10, 0.0001)), amplifier(hslider("[1]Drive Output", 0.8795, 0.1, 10, 0.0001)));
reverb = tw.reverb(sound(hslider("[3]Reverb[midi:ctrl 91]", 0.1, 0, 1, 0.001)), amplifier(hslider("[2]Reverb Input", 0.1, 0.01, 0.5, 0.001)));

speaker = tw.rotary[
  horn = sound(nentry("[4]Horn[style:menu{'Stop':0;'Slow':1;'Fast':2}]", 1, 0, 2, 1));
  drum = sound(nentry("[5]Drum[style:menu{'Stop':0;'Slow':1;'Fast':2}]", 1, 0, 2, 1));
  hornSlow = rotors(hslider("[0]Horn Slow[unit:rpm]", 40.32, 5, 200, 0.01));
  hornFast = rotors(hslider("[1]Horn Fast[unit:rpm]", 423.36, 100, 900, 0.01));
  drumSlow = rotors(hslider("[2]Drum Slow[unit:rpm]", 36, 5, 100, 0.01));
  drumFast = rotors(hslider("[3]Drum Fast[unit:rpm]", 357.3, 60, 600, 0.01));
  hornFaster = rotors(hslider("[4]Horn Faster[unit:s]", 0.161, 0.05, 2, 0.001));
  hornSlower = rotors(hslider("[5]Horn Slower[unit:s]", 0.321, 0.05, 2, 0.001));
  drumFaster = rotors(hslider("[6]Drum Faster[unit:s]", 4.127, 0.5, 10, 0.001));
  drumSlower = rotors(hslider("[7]Drum Slower[unit:s]", 1.371, 0.5, 10, 0.001));
  hornBrake = rotors(hslider("[8]Horn Brake", 0, 0, 1, 0.001));
  drumBrake = rotors(hslider("[9]Drum Brake", 0, 0, 1, 0.001));
  hornLevel = cabinet(hslider("[0]Horn Level", 0.7, 0, 1, 0.001));
  leak = cabinet(hslider("[1]Leak", 0.15, 0, 1, 0.001));
  hornWidth = cabinet(hslider("[2]Horn Width", 0, -1, 1, 0.01));
  drumWidth = cabinet(hslider("[3]Drum Width", 0, -1, 1, 0.01));
  hornRadius = cabinet(hslider("[4]Horn Radius[unit:cm]", 19.2, 9, 50, 0.1));
  drumRadius = cabinet(hslider("[5]Drum Radius[unit:cm]", 22, 9, 50, 0.1));
  hornSide = cabinet(hslider("[6]Horn Side[unit:cm]", 0, -20, 20, 0.1));
  hornHeight = cabinet(hslider("[7]Horn Height[unit:cm]", 0, -20, 20, 0.1));
  distance = cabinet(hslider("[8]Mic Distance[unit:cm]", 42, 9, 100, 0.1));
  angle = cabinet(hslider("[9]Mic Angle[unit:deg]", 180, 0, 180, 0.5));
  drumFilter = filter(1, 8, 811.9695, 1.6016, -38.9291);
  hornFilter1 = filter(2, 0, 4500, 2.7456, -30);
  hornFilter2 = filter(3, 7, 300, 1, -30);
];
// The filter of the drum is the first, those of the horn the two others
filter(n, type, f, q, g) = filters(hgroup("[%n]Filter %n", (
  nentry("[0]Filter %n Type[style:menu{'Low Pass':0;'High Pass':1;'Band Pass (skirt)':2;'Band Pass (peak)':3;'Notch':4;'All Pass':5;'Peaking':6;'Low Shelf':7;'High Shelf':8}]", type, 0, 8, 1),
  hslider("[1]Filter %n Frequency[unit:Hz]", f, 20, 8000, 0.01),
  hslider("[2]Filter %n Q", q, 0.1, 6, 0.0001),
  hslider("[3]Filter %n Gain[unit:dB]", g, -48, 48, 0.0001))));

// A switch without a click
through(off, effect) = ba.bypass_fade(ma.SR / 200, off, effect);
// The angles of the rotors, from 0 to 1, for an interface that shows them
hornAngle = speaker.hornAngle : sound(hbargraph("[7]Horn Angle[hidden:1]", 0, 1));
drumAngle = speaker.drumAngle : sound(hbargraph("[8]Drum Angle[hidden:1]", 0, 1));

process = through(1 - sound(checkbox("[1]Overdrive")), overdrive)
  : reverb
  <: through(sound(checkbox("[6]Bypass")), (+ : *(0.5) : speaker.cabinet))
  : attach(_, hornAngle), attach(_, drumAngle);
