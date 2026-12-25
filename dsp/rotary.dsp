declare name "Rotary";
declare author "Grame, after setBfree and its JSFX port by chmaha";
declare license "GPL-3.0-or-later";
declare version "0.5.0";

// The rotary speaker of the organ alone, for any instrument. The two inputs are added: the cabinet has one amplifier.
tw = library("tonewheel.lib");
ba = library("basics.lib");
si = library("signals.lib");
ma = library("maths.lib");

setup(x) = vgroup("[7]Setup", x);

speaker = tw.rotary[
  horn = nentry("[0]Horn[style:menu{'Stop':0;'Slow':1;'Fast':2}]", 1, 0, 2, 1);
  drum = nentry("[1]Drum[style:menu{'Stop':0;'Slow':1;'Fast':2}]", 1, 0, 2, 1);
  hornSlow = setup(hslider("[0]Horn Slow[unit:rpm]", 40.32, 5, 200, 0.01));
  hornFast = setup(hslider("[1]Horn Fast[unit:rpm]", 423.36, 100, 900, 0.01));
  drumSlow = setup(hslider("[2]Drum Slow[unit:rpm]", 36, 5, 100, 0.01));
  drumFast = setup(hslider("[3]Drum Fast[unit:rpm]", 357.3, 60, 600, 0.01));
  hornLevel = setup(hslider("[4]Horn Level", 0.7, 0, 1, 0.001));
  hornWidth = setup(hslider("[5]Horn Width", 0, -1, 1, 0.01));
  drumWidth = setup(hslider("[6]Drum Width", 0, -1, 1, 0.01));
  distance = setup(hslider("[7]Mic Distance[unit:cm]", 42, 23, 100, 0.1));
  angle = setup(hslider("[8]Mic Angle[unit:deg]", 180, 0, 180, 0.5));
];

process = + : ba.bypass_fade(ma.SR / 200, 1 - checkbox("[2]Drive"), tw.overdrive(hslider("[3]Character", 0, 0, 127, 1), 3.5675 * ba.db2linear(hslider("[4]Input[unit:dB]", 0, -30, 30, 0.1)), 0.8795))
  : speaker.cabinet : *(level), *(level) with { level = hslider("[5]Output[unit:dB]", 0, -30, 12, 0.1) : ba.db2linear : si.smoo; };
