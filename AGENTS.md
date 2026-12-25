# Agent instructions for faust-tonewheel

The Faust port of Lord of the Rinks, a JSFX of [DSP-Ports-JSFX](https://github.com/chmaha/DSP-Ports-JSFX) at the commit of
`reference/UPSTREAM_COMMIT`, itself a port of [setBfree](https://github.com/pantherb/setBfree). `README.md` describes the port, its
validation and its known differences.

- `dsp/tonewheel.lib` is the DSP, a documented library; `dsp/tonewheeltables.lib` its tables, generated (`make tables`, that also
  writes the programs of the original to `web/programs.js` and `plugin/programs.h`).
- `dsp/console.dsp` and `dsp/amplifier.dsp` are the two halves of the instrument, `dsp/organ.dsp` the two in one program,
  `dsp/rotary.dsp` the speaker alone. The controls and their labels are only there.
- `plugin/OrganHost.h` and `web/organ-engine.js` are the same host in two languages (keys, splits, controllers, programs): change
  them together, then run `make parity`. They find the controls by their **labels**.
- `plugin/OrganView.h` and `web/app.js` are the same interface. "Inside the instrument" is made from the groups of `Setup`.
- `make help` lists the commands. `web/wasm/` is generated and committed (`make web`): GitHub Pages serves it from `main`.
  `docs/tonewheel.md` and `tests/tonewheel_tests.dsp` come from the library (`make lib-doc`), the diagrams from
  `scripts/gen_diagrams.py` (`make diagrams`): a field that changes its name changes there too. `generated/`, `build/` and
  `plugin/resources/` are never committed.

## Rules

1. **The JSFX is the reference**; the sources of setBfree explain it. A change of `dsp/` runs `make check`, `make check-robust`,
   `make web`, `make web-test` and `make -j3 parity`. Bounds are not loosened to pass; a deliberate departure goes into the *Known
   differences* of the README.
2. **The copy.** `scripts/tap_jsfx.py` takes the approximations out of the JSFX: the port is compared with this copy, sample by
   sample, and with the original by octave. The script fails when a line that it changes is not found.
3. **One program for all the keys**, and not a voice for each: the wheels are shared.
4. **The page runs two programs, the plugin one.** V8 compiles the whole organ badly as a single loop (21 % of a core, and not 12).
5. **Both compilers.** The library and the programs compile with faust-rs and with the C++ `faust`, and hold in single precision.
6. **The original works by fragments** of 128 samples (`_fragment`): the keys, the drawbars and the rotors change at this pace, and
   the tests send their events at the start of a fragment. Above 60 kHz a fragment has more samples (`_ratio`).
7. **A knob glides** (`_glide`), from its place and not from 0. In the tests of parity, the knobs move while nothing sounds.
8. **The Faust libraries first.** A block that exists in them is called, not written again.
9. The version is that of `scripts/version.py`; `CHANGELOG.md` has a section for it. A tag `vX.Y.Z` makes GitHub build and
   publish the release (`.github/workflows/plugins.yml`).
10. The names of the instruments that are modelled are not used for this project, its programs or its presets.
