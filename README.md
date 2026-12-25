# Faust Tonewheel

A tonewheel organ and its rotary speaker, computed from a model of their parts, as a Faust library, a plugin and a web page. 91
wheels turn before their magnets, each key closes nine contacts that bounce, a scanner makes the vibrato, a tube amplifier bends
the sound, and a horn and a drum throw it round a cabinet. No recording is played.

This is the Faust port of [Lord of the Rinks](https://github.com/chmaha/DSP-Ports-JSFX), the JSFX version by chmaha of
[setBfree](https://github.com/pantherb/setBfree) by Fredrik Kilander, Robin Gareus, Ken Restivo and Will Panther (GPL-3.0 or
later). All the signal processing is Faust.

**[Try it in the browser](https://sletz.github.io/faust-tonewheel/)** ·
**[Documentation of the library, with its diagrams](docs/tonewheel.md)** ·
**[Plugins for macOS and Windows](https://github.com/sletz/faust-tonewheel/releases)**

![The web page while the demo plays: the horn and the drum, the drawbars, the two manuals and the pedals](docs/images/web.jpg)

*The web page: the horn and the drum are seen from above, between their microphones, and turn as fast as they are heard.*

![The plugin: the same controls, and the same keyboards](docs/images/plugin.jpg)

*The plugin (iPlug2).*

## What is in it

| | |
| --- | --- |
| [`dsp/tonewheel.lib`](dsp/tonewheel.lib) | the library, prefix `tw`: the organ, the scanner, the overdrive, the reverberation, the rotary speaker |
| `dsp/tonewheeltables.lib` | the gears, the wheels that are side by side, the bounces of the contacts, how the horn radiates |
| [`dsp/organ.dsp`](dsp/organ.dsp) | the whole instrument in one program, for all its keys: what the plugin runs |
| `dsp/console.dsp`, `dsp/amplifier.dsp` | its two halves, that the page runs one after the other |
| [`dsp/rotary.dsp`](dsp/rotary.dsp) | the amplifier and the rotary speaker alone, for any sound |
| [`plugin/`](plugin) | the iPlug2 plugin: standalone, VST3, CLAP, Audio Unit |
| [`web/`](web) | the page and its AudioWorklet |

**The wheels** are 91 sines, at the pitches that the gears of the motor give them, not quite in tune. They are the same for all the
keys: two notes that need a wheel share it, and the more keys are down, the weaker each one is.

**The contacts** of a key are nine, one for each drawbar. They bounce when they close: this is the click of the instrument. Each
has its own resistance, and a wheel is heard a little in the coil and in the wires of those beside it.

**The scanner** is a delay that moves, for three depths of vibrato and of chorus. **The percussion** is a harmonic that fades, and
that is ready again when all the keys of the upper manual are up.

**The speaker** has a horn and a drum, each with its speed and its inertia. Their sound reaches two microphones straight and from
the walls of the cabinet, along ways that get longer and shorter: the pitch, the level and the timbre move.

![The stages of the instrument, with the fields of the library](docs/images/tonewheel-model.svg)

The [documentation of the library](docs/tonewheel.md) also shows what a key takes from the wheels, the bounce of the contacts, the
cabinet from above, and the functions.

## Controls

| | |
| --- | --- |
| Drawbars | nine for each manual and for the pedals, from 0 to 8: 16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1' |
| Percussion | on or off, normal or soft, slow or fast, on the third or on the second harmonic. It takes the place of the 1' of the upper manual |
| Vibrato | V1 to V3, C1 to C3, for each manual |
| Overdrive, Character | the tube, and how fat it is |
| Swell, Reverb, Volume | |
| Horn, Drum | stopped, slow or fast. The page and the plugin move them together |
| Programs | the 110 of the original. Many change only a part of the instrument: a manual, the pedals, the rotors |
| Split, Transpose | the first manual can also play the pedals and the lower manual |
| Inside the instrument | the wheels and their crosstalk, the contacts, the percussion, the scanner, the rotors, the cabinet, its filters, the amplifier |

A MIDI keyboard plays the upper manual on the channel 1, the lower one on the channel 2 and the pedals on the channel 3. The
controllers are those of the original:

| Controller | |
| --- | --- |
| 70 to 78 | the drawbars of the channel, pushed in at 127 |
| 1, 64 | the speed of the rotors: the modulation wheel stops them in its middle; the pedal changes it |
| 11, 7 | swell |
| 80, 81, 82, 83 | percussion, soft, fast, second harmonic; 66 for the percussion on the channels 2 and 3 |
| 92, 31, 30, 95 | the vibrato, its switches for the upper and the lower manual, and both |
| 65, 93, 91 | overdrive, character, reverb |

A program change calls a program. The page and the plugin show what the controllers and the programs move.

## The library

```faust
tw = library("tonewheel.lib");
os = library("oscillators.lib");

// a chord of the upper manual, that is played twice in a second, through the rotary speaker
chord(m, k) = (m == 0) & ((k == 24) | (k == 28) | (k == 31)) & (os.lf_pulsetrain(2, 0.5) > 0);
process = tw.organ[down = chord; drawbar(m, b) = 8 * (b < 4); percussion = 1;].sound : tw.rotary[horn = 2; drum = 2;].cabinet;
```

`organ` and `rotary` are environments: a part of the instrument is changed by replacing its field.

```faust
clean = tw.organ[attack = 3; compartment = 0; strip = 0; wiring = 0; gears = 2;];   // no click, no crosstalk, an equal temperament
```

The library compiles with [faust-rs](https://github.com/grame-cncm/faust-rs) and with the C++ compiler of Faust, in single or in
double precision. Every function is documented in [docs/tonewheel.md](docs/tonewheel.md); `make check-lib` compiles and runs what
the documentation shows, with both.

## The plugin

To build it, with `faust-rs`, the headers of `faust`, CMake and a C++20 compiler:

```sh
make iplug2     # iPlug2 and the VST3 and CLAP SDKs, at pinned versions, in build/iPlug2
make plugin     # build/plugin/out/FaustTonewheel.{app,vst3,clap,component}; installs nothing
```

[The workflow](.github/workflows/plugins.yml) builds the same on GitHub, for macOS (Apple silicon and Intel) and Windows, and
runs Steinberg's validator and `auval` on the macOS plugins. The archives are kept with each run; a tag `vX.Y.Z` publishes them as
a [release](https://github.com/sletz/faust-tonewheel/releases).

The binaries are **not notarized** by Apple: on macOS, run this on the unpacked folder first.

```sh
xattr -dr com.apple.quarantine "Faust Tonewheel"
```

Then copy the plugins you use into the folders of `~/Library/Audio/Plug-Ins` (`Components`, `VST3`, `CLAP`), or open the
application.

## The web page

`make web-serve` serves it on <http://127.0.0.1:8099/web/>; the compiled programs are in the repository. It plays from the mouse,
the computer keyboard, a touch screen or a MIDI keyboard.

## Checked

### Against the original

`make parity` runs the JSFX in [ysfx](https://github.com/JoepVanlier/ysfx), gives both the same notes, and subtracts the results.

setBfree is written to be fast on a small computer: a wheel is a table whose size is a whole number of samples, the scanner has 2048
places, a crosstalk under -96 dB is left out. The port does not do so. So it is compared with a copy of the JSFX without these
approximations, that `scripts/tap_jsfx.py` makes; then a chord that is held is compared with the JSFX as it is, by octave.

| | Compared | Difference |
| --- | --- | ---: |
| The organ: keys, drawbars, clicks, crosstalk, percussion, scanner | 18 settings | under -125 dB |
| The overdrive and the reverberation | 7 settings | under -120 dB |
| The rotary speaker: speeds, inertia, place, filters | 12 settings | under -114 dB, and -92 dB when a brake stops a rotor |
| Everything at once | at 44.1 and 48 kHz, and a full organ that drives the overdrive hard | -107 dB |
| The web page (WebAssembly) and the plugin (C++) | 8 seconds of music, with splits, programs and all the controllers | -93 dB, worst sample |
| Against the JSFX as it is | the levels of the octaves of a chord, 3 settings | 0.25 dB |

`make check-robust` runs [faustcheck](https://github.com/grame-cncm/faustcheck) on the programs: controls at their bounds and
jumping between them, second `init`, two minutes at 192 kHz, other sample rates, single against double precision, pitch, clicks. One
deviation is accepted, in `long-baseline.json`: in single precision the phases of the wheels drift in a minute.

### Cost

On one core of an Apple M5 at 48 kHz: 4 % for the plugin, 10 to 12 % for the WebAssembly in Node. It is the same for one key and for
all of them.

## Known differences with the original

- **The wheels turn at the pitch of their gears.** The tables of the original round it, by up to 0.3 cents.
- **The contacts.** Each wheel has always the same bounce. In the original it depends on the wheels that sound already, and its
  noise on the pitch of the wheels and on the sampling rate.
- **What moves, glides.** A drawbar takes 128 samples to move, and the other knobs 5 to 50 ms. In the original they jump, and click.
- **The scanner** goes round without steps, and its delays are times: the vibrato is the same at any sampling rate.
- **Above 60 kHz**, the filters that are made of samples keep the sound that they have at 48 kHz.
- **A rotor with a brake** arrives at its place; the original jumps over the last 0.04 degrees.
- **A split takes the place of the one before.** In the original they add up, and a split that changes under a key loses its note.
- The original can also transpose each manual, learn MIDI controllers and keep programs of the user: this is not done here.
- Volume is added. The interface is new.

The resistors of two wheels of the original are written twice and those of two others are missing (34 and 76, 38 and 78 in the list
of the terminals): the port keeps it.

## Not affiliated

This project has no link with the makers of the organs and of the speakers that it models, nor with the owners of their names.

## License

GPL-3.0-or-later, as the JSFX version: see [LICENSE](LICENSE), and [NOTICE](NOTICE) for who wrote what. The model of the instrument
is the work of the authors of setBfree; the JSFX version, that the port follows, is the work of chmaha.
