#!/usr/bin/env python3
"""The port against the JSFX, sample by sample: dsp/organ.dsp rendered by faustprobe, the JSFX by tests/render_jsfx.cpp.

  python3 tests/parity.py RENDER_JSFX LordOfTheRinks.jsfx COPY.jsfx

Each case is compared with the copy of scripts/tap_jsfx.py, that computes without the approximations of the original, under a
bound in dB below the sound. Then a held chord is compared with the original itself, by octave: its wheels are wave tables, whose
pitch is not quite the same, and the samples drift apart.
"""
import os
import subprocess
import sys
import tempfile
import threading
from concurrent.futures import ThreadPoolExecutor

import numpy as np

RENDER, ORIGINAL, COPY = sys.argv[1:]
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PROBE = os.environ.get('FAUSTPROBE', 'faustprobe')
FRAGMENT = 128                             # the original reads its keys and its knobs at this pace
BOUND = -100
BRAKES = -85                               # the original jumps over the last 0.04 degrees before the place where a rotor stops

# The sliders of the JSFX, by the names of dsp/organ.dsp
SLIDERS = {f'{m} {b + 1}': 9 * i + b + 1 for i, m in enumerate(('Upper', 'Lower', 'Pedal')) for b in range(9)}
SLIDERS |= {name: 28 + i for i, name in enumerate(('Percussion', 'Soft', 'Fast', 'Second', 'Vibrato', 'Vibrato Upper', 'Vibrato Lower', 'Swell',
                                                   'Horn', 'Drum', 'Overdrive', 'Character', 'Reverb'))}
SLIDERS |= {'Tuning': 45, 'Gears': 46, 'Compartment': 51, 'Strip': 52, 'Wiring': 53, 'Attack': 56, 'Click': 57, 'Release': 60, 'Click Off': 61}
SLIDERS |= {name: 62 + i for i, name in enumerate(('Scanner Rate', 'Depth 1', 'Depth 2', 'Depth 3', 'Fast Decay', 'Slow Decay', 'Normal Level', 'Soft Level',
                                                   'Percussion Level', 'Horn Slow', 'Horn Fast', 'Drum Slow', 'Drum Fast', 'Horn Faster', 'Horn Slower',
                                                   'Drum Faster', 'Drum Slower', 'Horn Level', 'Leak', 'Horn Width', 'Drum Width', 'Horn Radius', 'Drum Radius',
                                                   'Horn Brake', 'Drum Brake', 'Mic Angle', 'Horn Side', 'Horn Height', 'Mic Distance', 'Bypass'))}
SLIDERS |= {f'Filter {n} {k}': 92 + 4 * (n - 1) + i for n in (1, 2, 3) for i, k in enumerate(('Type', 'Frequency', 'Q', 'Gain'))}
SLIDERS |= {'Reverb Input': 104, 'Drive': 105, 'Drive Output': 106}


def jsfx(path, notes, knobs, moves, frames, rate):
    """notes: (manual, key, on, off); moves: (frame, name, value)."""
    out = os.path.join(TMP, f'j{threading.get_ident()}.f64')
    scale = lambda name, v: v * 127 if name == 'Swell' else v
    args = [f'slider={SLIDERS[k]}:{scale(k, v)}' for k, v in knobs.items()] + [f'slider={SLIDERS[k]}:{scale(k, v)}@{f}' for f, k, v in moves]
    for m, k, on, off in notes:
        note = k + (24 if m == 2 else 36)
        args += [f'{on}:{144 + m}:{note}:100', f'{off}:{128 + m}:{note}:0']
    subprocess.run([RENDER, path, out, str(rate), str(frames), *args], check=True)
    return np.fromfile(out).reshape(-1, 2)


def port(notes, knobs, moves, frames, rate):
    out = os.path.join(TMP, f'p{threading.get_ident()}.npy')
    events = moves + [e for m, k, on, off in notes for e in ((on, 'ulp'[m] + str(k), 1), (off, 'ulp'[m] + str(k), 0)) if e[0] < frames]
    args = [a for k, v in knobs.items() for a in ('--set', f'{k.replace(" ", "_")}={v}')]
    args += [a for f, k, v in events for a in ('--at', str(f), f'{k.replace(" ", "_")}={v}')]
    r = subprocess.run([PROBE, '--double', '-I', os.path.join(ROOT, 'dsp'), '--sr', str(rate), '-n', str(frames), '--in', 'zero', '--quiet', '--out', out, *args,
                        os.path.join(ROOT, 'dsp', 'organ.dsp')], capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(r.stderr)
    return np.load(out)


def level(x):
    return np.sqrt(np.mean(x ** 2))


def f(seconds, rate=48000):
    return int(seconds * rate) // FRAGMENT * FRAGMENT


CHORD = [(0, 24, .5, 1.3), (0, 31, .7, 1.2), (1, 10, .9, 1.6), (2, 3, 1., 1.5), (0, 24, 1.5, 1.8)]
WIDE = [(0, k, .5 + .03 * i, 1.7) for i, k in enumerate((0, 5, 13, 30, 45, 60))] + [(1, k, .6 + .03 * i, 1.7) for i, k in enumerate((2, 20, 41, 58))] + [(2, 0, .6, 1.4), (2, 31, .7, 1.5)]
DRY = {'Bypass': 1, 'Reverb': 0}           # the organ alone
SAFE = {'Attack': 3, **DRY}                # and without its clicks: in the original their noise changes with the pitch of the wheels, and with the sample rate
PLAIN = {'Reverb': 0}                      # through the speaker
FAST = {'Horn': 2, 'Drum': 2}
VIBRATO = {'Vibrato Upper': 1, 'Vibrato Lower': 1}
STOPS = {'Percussion': 1, **VIBRATO, 'Overdrive': 1}

# name: notes, knobs, moves (time, name, value)
CASES = {
    'as it is when it opens': (CHORD, {}, []),
    'wheels, clicks': (CHORD, DRY, []),
    'wheels, all the keyboard': (WIDE, {**DRY, **{f'{m} {b}': (3 * b) % 9 for m in ('Upper', 'Lower', 'Pedal') for b in range(1, 10)}}, []),
    'wheels, contacts on a cosine': (CHORD, {**DRY, 'Attack': 2, 'Release': 2}, []),
    'wheels, contacts on a line, soft click': (CHORD, {**DRY, 'Click': 0.1, 'Release': 3}, []),
    'wheels, 50 Hz, tuned to 415': (WIDE, {**SAFE, 'Gears': 1, 'Tuning': 415}, []),
    'wheels, equal temperament': (WIDE, {**SAFE, 'Gears': 2, 'Tuning': 442.5}, []),
    'wheels, strong crosstalk': (WIDE, {**DRY, 'Compartment': 0.08, 'Strip': 0.1, 'Wiring': 0.2}, []),
    'wheels, no crosstalk': (CHORD, {**SAFE, 'Compartment': 0, 'Strip': 0, 'Wiring': 0}, []),
    'swell': (CHORD, {**DRY, 'Swell': 0.5}, [(1., 'Swell', 1)]),
    'percussion, third, fast': (CHORD, {**DRY, 'Percussion': 1, 'Upper 9': 8}, []),
    'percussion, second, slow, soft': (CHORD, {**DRY, 'Percussion': 1, 'Second': 1, 'Fast': 0, 'Soft': 1}, []),
    'percussion, its times and levels': (CHORD, {**DRY, 'Percussion': 1, 'Fast Decay': 0.8, 'Normal Level': 0.5, 'Percussion Level': 20}, []),
    'percussion, its soft level': (CHORD, {**DRY, 'Percussion': 1, 'Fast': 0, 'Soft': 1, 'Slow Decay': 0.7, 'Soft Level': 0.3}, []),
    'vibrato V1, upper': (CHORD, {**DRY, 'Vibrato': 0, 'Vibrato Upper': 1}, []),
    'chorus C2, lower': (CHORD, {**DRY, 'Vibrato': 3, 'Vibrato Lower': 1}, []),
    'chorus C3': (CHORD, {**DRY, 'Vibrato': 5, **VIBRATO}, []),
    'vibrato, rate and depth': (CHORD, {**DRY, **VIBRATO, 'Scanner Rate': 11, 'Depth 3': 12}, []),
    'overdrive': (CHORD, {**DRY, 'Overdrive': 1}, []),
    'overdrive, character 20': (CHORD, {**DRY, 'Overdrive': 1, 'Character': 20}, []),
    'overdrive, character 50': (CHORD, {**DRY, 'Overdrive': 1, 'Character': 50}, []),
    'overdrive, character 110': (CHORD, {**DRY, 'Overdrive': 1, 'Character': 110}, []),
    'overdrive, driven hard': (WIDE, {**DRY, 'Overdrive': 1, 'Drive': 9, 'Drive Output': 0.4}, []),
    'reverberation': (CHORD, {**DRY, 'Reverb': 0.6, 'Reverb Input': 0.3}, []),
    'reverberation, at 44100 Hz': (CHORD, {**SAFE, 'Reverb': 0.6, 'Reverb Input': 0.3}, []),
    'speaker, stopped': (CHORD, {**PLAIN, 'Horn': 0, 'Drum': 0}, []),
    'speaker, slow': (CHORD, PLAIN, []),
    'speaker, fast': (CHORD, {**PLAIN, **FAST}, []),
    'speaker, horn alone': (CHORD, {**PLAIN, 'Horn': 2, 'Drum': 0, 'Horn Level': 0.4, 'Leak': 0.5}, []),
    'speaker, speeds and inertia': (CHORD, {**PLAIN, **FAST, 'Horn Fast': 600, 'Drum Fast': 200, 'Horn Faster': 0.6, 'Drum Faster': 1}, [(1.1, 'Horn', 1), (1.1, 'Drum', 0)]),
    'speaker, slow speeds': (CHORD, {**PLAIN, 'Horn Slow': 80, 'Drum Slow': 20, 'Horn Slower': 1, 'Drum Slower': 0.6}, [(1.1, 'Horn', 0), (1.1, 'Drum', 0)]),
    'speaker, brakes': (CHORD, {**PLAIN, 'Horn Brake': 0.3, 'Drum Brake': 0.7, 'Horn': 2, 'Horn Slower': 0.06, 'Drum Slower': 0.5}, [(0.8, 'Horn', 0), (0.8, 'Drum', 0)]),
    'speaker, microphones': (CHORD, {**PLAIN, **FAST, 'Horn Width': 0.3, 'Drum Width': -0.6, 'Mic Angle': 90, 'Mic Distance': 70}, []),
    'speaker, size and place': (CHORD, {**PLAIN, **FAST, 'Horn Radius': 30, 'Drum Radius': 12, 'Horn Side': 6, 'Horn Height': -9}, []),
    'filters: high pass, band pass, peak': (CHORD, {**PLAIN, 'Filter 1 Type': 1, 'Filter 2 Type': 2, 'Filter 3 Type': 6, 'Filter 3 Gain': 9}, []),
    'filters: band pass, notch, all pass': (CHORD, {**PLAIN, 'Filter 1 Type': 3, 'Filter 2 Type': 4, 'Filter 3 Type': 5}, []),
    'filters: low pass, shelves': (CHORD, {**PLAIN, 'Filter 1 Type': 0, 'Filter 2 Type': 7, 'Filter 2 Gain': 6, 'Filter 3 Type': 8, 'Filter 3 Q': 0.5}, []),
    'everything, at 44100 Hz': (WIDE, {**STOPS, **FAST, 'Attack': 3, 'Character': 60, 'Reverb': 0.25, 'Second': 1}, []),
    'full organ, driven': ([(0, k, .5, 1.8) for k in (36, 40, 43, 48, 52)] + [(1, k, .5, 1.8) for k in (16, 21, 26)] + [(2, 12, .5, 1.8)],
                           {**{f'Upper {b + 1}': 8 for b in range(9)}, 'Lower 1': 8, 'Lower 2': 3, 'Lower 3': 8, 'Pedal 1': 8, 'Pedal 3': 8,
                            'Vibrato': 5, 'Vibrato Upper': 1, 'Overdrive': 1, 'Swell': 1, 'Reverb': 0.1, **FAST}, []),
    'everything': (WIDE, {**STOPS, **FAST, 'Character': 60, 'Reverb': 0.25, 'Second': 1}, []),
}


def case(item):
    name, (notes, knobs, moves) = item
    rate, frames = 44100 if name.endswith('44100 Hz') else 48000, f(2)
    notes = [(m, k, f(a), f(b)) for m, k, a, b in notes]
    moves = [(f(t), k, v) for t, k, v in moves]
    x, y = jsfx(COPY, notes, knobs, moves, frames, rate), port(notes, knobs, moves, frames, rate)
    start = f(.25)                         # the gain of the original comes down from 1 when it opens
    error, sound = level((y - x)[start:]), level(x[start:])
    db = 20 * np.log10(error / sound + 1e-30)
    return db < (BRAKES if 'brakes' in name else BOUND) and sound > 1e-3, db, f'{name:42s} {db:7.1f} dB'


def held(item):
    """A chord that is held: the levels of its octaves, against the original."""
    name, knobs = item
    rate, frames = 48000, f(6)
    notes = [(m, k, f(.25), frames + FRAGMENT) for m, k in ((0, 24), (0, 31), (1, 10), (2, 3))]
    power = []
    for a in (jsfx(ORIGINAL, notes, knobs, [], frames, rate), port(notes, knobs, [], frames, rate)):
        tail = a[rate:, 0]
        spectrum = np.abs(np.fft.rfft(tail * np.hanning(len(tail)))) ** 2
        hz = np.fft.rfftfreq(len(tail), 1 / rate)
        power.append(10 * np.log10([spectrum[(hz >= lo) & (hz < 2 * lo)].sum() for lo in 31.25 * 2. ** np.arange(9)]))
    heard = power[0] > power[0].max() - 60
    worst = np.abs(power[1] - power[0])[heard].max()
    return worst < 0.3, worst, f'against the original, {name}: octaves within {worst:.3f} dB'


def guarded(job):
    try:
        return job[0](job[1])
    except Exception as e:
        return False, 0, f'{job[1][0]}: {e}'


with tempfile.TemporaryDirectory() as TMP, ThreadPoolExecutor(int(os.environ.get('JOBS', 6))) as pool:
    chosen = os.environ.get('CASES', '')      # a part of the names of the cases to run
    jobs = [(case, c) for c in CASES.items() if chosen in c[0]] + [(held, c) for c in {'the organ alone': DRY, 'as it opens': {}, 'everything on': {**STOPS, **FAST}}.items() if not chosen]
    results = list(pool.map(guarded, jobs))
for ok, _, line in results:
    print('ok  ' if ok else 'FAIL', line)
bad = sum(not ok for ok, _, _ in results)
print(f'{len(results)} cases, {bad} failed; the worst against the copy: {max(db for ok, db, _ in results if db < 0):.1f} dB')
sys.exit(bool(bad))
