# Changelog

## 0.5.0

First version: the Faust port of Lord of the Rinks, the JSFX version of setBfree.

- `dsp/tonewheel.lib`: the organ with its wheels, its contacts, its percussion and its scanner; the overdrive, the reverberation, and
  the rotary speaker.
- `dsp/organ.dsp`, the whole instrument, `dsp/console.dsp` and `dsp/amplifier.dsp`, its two halves, and `dsp/rotary.dsp`, the speaker
  alone.
- `docs/tonewheel.md`, its documentation, with diagrams of the instrument, of a key, of the speaker and of the functions.
- A web page, and an iPlug2 plugin: standalone, VST3, CLAP and Audio Unit, with the 110 programs, the splits and the controllers of
  the original.
- Tests against the JSFX, run by ysfx.
