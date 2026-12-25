declare name "Tonewheel";
declare author "Grame, after setBfree and its JSFX port by chmaha";
declare license "GPL-3.0-or-later";
declare version "0.5.0";
declare options "[midi:on]";

// The whole instrument, from its keys to its rotary speaker. It is one program for all the keys: compile it without `-nvoices`.
// The upper manual is on the MIDI channel 1, the lower one on the channel 2, the pedals on the channel 3.
process = component("console.dsp") : component("amplifier.dsp");
