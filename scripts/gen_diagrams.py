#!/usr/bin/env python3
"""The diagrams of the documentation of tonewheel.lib, docs/images/tonewheel-{model,keys,rotary,library}.svg, in the style of
those of faust-forklift. `make diagrams` writes them. The curves are the ones of the library, computed by faustprobe."""
import math
import os
import re
import subprocess
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / 'docs/images'
LIGHT = dict(page='#ffffff', edge='#d0d7de', ink='#24292f', quiet='#57606a', key='#0b7a6b', box='#ffffff', line='#6e7781',
             b1='#fdf0e2', b2='#e2f3f0', b3='#e6eff9', b4='#f0ebf7', steel='#9aa5af', brass='#d9a94a', felt='#c9b8a2', glow='#bfe6df')
DARK = dict(page='#0d1117', edge='#30363d', ink='#e6edf3', quiet='#9da7b1', key='#4fd1bd', box='#161b22', line='#6e7681',
            b1='#33241a', b2='#12302c', b3='#172536', b4='#271f36', steel='#8c96a0', brass='#c9973a', felt='#8a7965', glow='#1d5a51')


def style():
    def colors(c):
        return f'''
    .page {{ fill: {c['page']}; stroke: {c['edge']} }}
    text {{ fill: {c['ink']} }}
    .quiet, .rate, .l, .f {{ fill: {c['quiet']} }}
    .k {{ fill: {c['key']} }}
    .b1 {{ fill: {c['b1']} }} .b2 {{ fill: {c['b2']} }} .b3 {{ fill: {c['b3']} }} .b4 {{ fill: {c['b4']} }}
    .box {{ fill: {c['box']}; stroke: {c['line']} }}
    .key {{ stroke: {c['ink']} }}
    .s, .w, .o {{ stroke: {c['ink']} }}
    .c, .cell {{ stroke: {c['key']} }}
    .thin {{ stroke: {c['quiet']} }}
    .is {{ fill: {c['ink']} }} .ic {{ fill: {c['key']} }}
    .steel {{ fill: {c['steel']}; stroke: {c['ink']} }} .brass {{ fill: {c['brass']}; stroke: {c['ink']} }}
    .felt {{ fill: {c['felt']}; stroke: {c['ink']} }} .ghost {{ stroke: {c['key']} }} .glow {{ fill: {c['glow']} }}
    .on {{ fill: #24292f; font-weight: bold }} .halo {{ stroke: {c['page']} }}'''
    return f'''  <style>
    text {{ font-size: 13px }}
    .bt {{ font-size: 16px; font-weight: bold }}
    .t {{ font-size: 14.5px; font-weight: bold }}
    .rate {{ font-style: italic }}
    .l {{ font-size: 12px }}
    .k, .f {{ font-family: Menlo, Consolas, monospace; font-size: 11.5px }}
    .k {{ font-weight: bold }}
    .box {{ stroke-width: 1.2 }}
    .halo {{ stroke-width: 4; paint-order: stroke }}
    .key {{ stroke-width: 2.2 }}
    .s {{ fill: none; stroke-width: 1.8 }}
    .w, .cell, .o {{ fill: none; stroke-width: 1.7; stroke-linejoin: round; stroke-linecap: round }}
    .o {{ stroke-width: 2.8 }}
    .c {{ fill: none; stroke-width: 1.6; stroke-dasharray: 5 4 }}
    .thin {{ fill: none; stroke-width: 1 }}
    .steel, .brass, .felt {{ stroke-width: 1.2 }}
    .ghost {{ fill: none; stroke-width: 1.4; stroke-dasharray: 5 4 }}{colors(LIGHT)}
    @media (prefers-color-scheme: dark) {{{colors(DARK)}
    }}
  </style>
  <defs>
    <marker id="s" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="9" markerHeight="9" markerUnits="userSpaceOnUse" orient="auto-start-reverse"><path d="M0 0 L10 5 L0 10 z" class="is"/></marker>
    <marker id="c" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="9" markerHeight="9" markerUnits="userSpaceOnUse" orient="auto-start-reverse"><path d="M0 0 L10 5 L0 10 z" class="ic"/></marker>
  </defs>'''


class Drawing:
    def __init__(self, height, title, desc):
        self.out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 {height}" font-family="Helvetica, Arial, sans-serif" '
                    'role="img" aria-labelledby="title desc">', f'  <title id="title">{title}</title>', f'  <desc id="desc">{desc}</desc>', style(),
                    f'  <rect x="0.5" y="0.5" width="999" height="{height - 1}" rx="12" class="page"/>']
        self.head, self.bands = len(self.out), []   # the bands are drawn first, under the arrows

    def add(self, s):
        self.out.append('  ' + s)

    def text(self, x, y, s, cls='', anchor='middle'):
        self.add(f'<text x="{x}" y="{y}" class="{cls}" text-anchor="{anchor}">{escape(s)}</text>')

    def band(self, y, h, n, title, rate=''):
        self.bands.append(f'  <rect x="10" y="{y}" width="980" height="{h}" rx="10" class="b{n}"/>')
        self.text(34, y + 24, title, 'bt', 'start')
        if rate:
            self.text(974, y + 24, rate, 'rate', 'end')

    def box(self, x, y, w, h, title, *lines, key=False):
        """A line is plain text, k:fields or f:names of the library."""
        self.add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="7" class="box{" key" if key else ""}"/>')
        at = y + h / 2 - (len(lines) * 17) / 2 + 5
        self.text(x + w / 2, at, title, 't')
        for i, line in enumerate(lines):
            m = re.match(r'([kf]):(.*)', line)
            self.text(x + w / 2, at + 18 + 17 * i, m[2] if m else line, m[1] if m else 'd')

    def path(self, d, cls, marker=''):
        self.add(f'<path d="{d}" class="{cls}"{marker}/>')

    def arrow(self, *points, kind='s', head=True):
        self.path('M' + ' L'.join(f'{x} {y}' for x, y in points), kind, f' marker-end="url(#{kind})"' if head else '')

    def dot(self, x, y, cls='is'):
        self.add(f'<circle cx="{x}" cy="{y}" r="3.2" class="{cls}"/>')

    def legend(self, y, *items):
        x = 34
        for kind, name, meaning in items:
            if kind in 'sc':
                self.arrow((x, y - 4), (x + 36, y - 4), kind=kind)
                x += 44
            else:
                self.text(x, y, name, kind, 'start')
                x += round(len(name) * 7 + 9)
            self.text(x, y, meaning, 'd', 'start')
            x += round(len(meaning) * 6.4 + 26)

    def save(self, name):
        (DOCS / name).write_text('\n'.join(self.out[:self.head] + self.bands + self.out[self.head:]) + '\n</svg>\n', encoding='utf-8')


def curves(frames, *expressions, every=1):
    """The values of expressions of the library, one list for each output."""
    command = [os.environ.get('FAUSTPROBE', 'faustprobe'), '--double', '-I', str(ROOT / 'dsp'), '--sr', '48000', '--in', 'zero', '-n', str(frames), '--every', str(every)]
    for e in expressions:
        command += ['--eval', e]
    done = subprocess.run(command + [str(ROOT / 'dsp/tonewheel.lib')], capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(done.stderr)
    rows = [[float(x) for x in line.split(',')[1:]] for line in done.stdout.splitlines() if re.match(r'\d+,', line)]
    return [list(c) for c in zip(*rows)]


def plot(points, x, y):
    return 'M' + ' L'.join(f'{x(a):.1f} {y(b):.1f}' for a, b in points)


FEET = ("16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'")


def model():
    d = Drawing(858, 'The structure of the instrument of tonewheel.lib',
                'The keys close contacts, that take the sound of the wheels through the drawbars. 91 wheels turn at the pitches that the gears give them. Their sum '
                'goes straight, or through the scanner, or to the percussion. Then come the overdrive, the reverberation, and a cabinet with a horn and a drum that turn.')
    d.band(10, 156, 1, 'What each wheel gives', 'organ · once for 128 samples')
    d.box(34, 46, 200, 104, 'Keys', 'two manuals of 61 keys,', '32 pedals', 'k:down')
    d.box(282, 46, 200, 104, 'Contacts', 'nine for each key, each on', 'its wheel, with a resistance')
    d.box(530, 46, 200, 104, 'Drawbars', 'nine for each manual;', 'their wires are side by side', 'k:drawbar, wiring', key=True)
    d.box(778, 46, 196, 104, 'Terminals', 'a wheel is heard in', 'the one beside it', 'k:compartment, strip')
    for x in (234, 482, 730):
        d.arrow((x, 98), (x + 48, 98), kind='c')
    d.band(196, 156, 2, 'The wheels: 91 times, at each sample')
    d.box(34, 232, 200, 104, 'Motor and gears', 'twelve pairs of gears', 'k:tuning, gears', 'k:frequency')
    d.box(282, 232, 200, 104, 'Wheel', 'a sine, the same for all', 'the keys', key=True)
    d.box(530, 232, 444, 104, 'Bounce', 'from its last level to the new one, with the click of the contacts', 'k:attack, click, clickShortest, clickLongest', 'k:release, clickOff', key=True)
    d.arrow((234, 284), (282, 284), kind='c')
    d.arrow((482, 284), (530, 284))
    d.arrow((876, 150), (876, 232), kind='c')
    d.text(866, 186, 'its level, for each way out', 'l', 'end')
    d.band(382, 190, 3, 'Three ways out', 'organ.sound')
    d.box(34, 444, 200, 104, 'Percussion', 'fades until all the keys are up', 'k:percussion, soft, fast', 'k:second, fastDecay ...')
    d.box(282, 444, 200, 104, 'Scanner', 'a delay that moves', 'f:scanner', 'k:vibrato, scannerRate', key=True)
    d.box(530, 444, 200, 104, 'Straight', 'the pedals, and the manuals', 'that have no vibrato')
    d.box(778, 444, 196, 104, 'Swell', 'and the more keys are down,', 'the weaker each one', 'k:swell')
    d.arrow((752, 336), (752, 424), head=False)
    d.arrow((752, 424), (134, 424), (134, 444))
    for x in (382, 630):
        d.arrow((x, 424), (x, 444))
        d.dot(x, 424)
    d.text(742, 372, 'the sums of the 91 wheels', 'l', 'end')
    d.arrow((134, 548), (134, 560), (754, 560), (754, 496), (778, 496))
    d.arrow((382, 548), (382, 560), head=False)
    d.dot(382, 560)
    d.arrow((730, 496), (754, 496), head=False)
    d.dot(754, 496)
    d.band(602, 218, 4, 'The amplifier and the speaker', 'the functions')
    d.box(34, 672, 190, 84, 'Overdrive', 'a tube, its supply sags', 'f:overdrive')
    d.box(272, 672, 190, 84, 'Reverberation', 'four combs, three all-pass', 'f:reverb')
    d.box(530, 634, 300, 74, 'Horn', 'two filters, six ways out', 'k:horn, hornFilter1, hornRadius ...', key=True)
    d.box(530, 730, 300, 74, 'Drum', 'six ways out, one filter', 'k:drum, drumFilter, drumRadius ...', key=True)
    d.arrow((876, 548), (876, 587), (21, 587), (21, 714), (34, 714))
    d.arrow((224, 714), (272, 714))
    d.arrow((462, 714), (496, 714), (496, 671), (530, 671))
    d.arrow((496, 714), (496, 767), (530, 767))
    d.dot(496, 714)
    d.text(840, 660, 'rotary.cabinet', 'f', 'start')
    d.arrow((830, 671), (860, 671), (860, 719), (884, 719))
    d.arrow((830, 767), (860, 767), (860, 719), head=False)
    d.dot(860, 719)
    d.text(892, 724, 'left, right', 't', 'start')
    d.legend(844, ('k', 'swell', 'field of organ or of rotary'), ('f', 'scanner', 'function of the library'), ('s', '', 'sound'), ('c', '', 'what sets the sound'))
    d.save('tonewheel-model.svg')


def keys():
    k = 24                                              # the middle C
    wheels = [round(x[0]) for x in curves(1, *(f"_wheel({b}, {k})" for b in range(9)))]
    pitch = [x[0] for x in curves(1, *(f'organ.frequency({w})' for w in wheels))]
    steps = [round(x[0]) for x in curves(1, *(f'_step({b})' for b in range(9)))]
    d = Drawing(620, 'A key of the organ: its wheels, its contacts and its bounce',
                'The middle C closes nine contacts, one for each drawbar, on the wheels ' + ', '.join(map(str, wheels)) + '. At the bottom: the resistance of the '
                'contacts of four drawbars along the keyboard, how contacts bounce when they close, and how far from an equal temperament the gears are.')
    d.text(34, 34, 'The middle C closes nine contacts', 'bt', 'start')
    d.text(350, 34, 'its wheels, their pitch, and how far they are from the key, in semitones; other keys use them too', 'd', 'start')
    d.add('<rect x="34" y="62" width="46" height="150" rx="4" class="box key"/>')
    d.text(57, 200, 'C', 't')
    d.path('M80 92 H962', 'o')
    d.text(92, 84, 'the key', 'l', 'start')
    for b in range(9):
        x = 144 + 98 * b
        d.path(f'M{x} 92 V104', 'w')
        d.dot(x, 92)
        d.path(f'M{x} 104 l12 16', 'cell')
        d.path(f'M{x} 126 V148', 'w')
        d.add(f'<circle cx="{x}" cy="124" r="2.600" class="ic"/>')
        d.add(f'<rect x="{x - 25}" y="148" width="50" height="24" rx="5" class="{("felt", "felt", "box", "box", "steel", "box", "steel", "steel", "box")[b]}"/>')
        d.text(x, 165, FEET[b], 't')
        d.path(f'M{x} 172 V196', 'w')
        teeth = 12
        points = ' L'.join(f'{x + (21 + 3 * (i % 4 in (1, 2))) * math.cos(math.pi * i / teeth / 2):.1f} {220 + (21 + 3 * (i % 4 in (1, 2))) * math.sin(math.pi * i / teeth / 2):.1f}' for i in range(4 * teeth))
        d.add(f'<path d="M{points} z" class="brass"/>')
        d.add(f'<text x="{x}" y="225" text-anchor="middle" class="on">{wheels[b]}</text>')
        d.text(x, 262, f'{pitch[b]:.1f} Hz', 'l')
        d.text(x, 278, f'{steps[b]:+d}'.replace('-', '\u2212') if steps[b] else '0', 'k')
    d.bands.append('  <rect x="10" y="296" width="980" height="314" rx="10" class="b2"/>')

    def frame(x, w, title, *lines):
        d.text(x, 324, title, 't', 'start')
        for i, line in enumerate(lines):
            d.text(x, 342 + 16 * i, line, 'd', 'start')
        d.add(f'<rect x="{x}" y="374" width="{w}" height="170" class="box"/>')

    # The resistance of the contacts along a manual
    x0, w = 66, 262
    frame(x0, w, 'The resistance of the contacts', 'in dB, from C2 to C7: the bass keys take less', "of the 16', the treble keys less of the 1'")
    X, Y = lambda n: x0 + n / 61 * w, lambda db: 459 - db / 12 * 85
    d.path(' '.join(f'M{X(12 * o):.1f} 544 v-5' for o in range(1, 6)) + f' M{x0} {Y(0)} h{w}', 'thin')
    for db in (-10, 0, 10):
        d.text(x0 - 6, Y(db) + 4, str(db).replace('-', '\u2212'), 'l', 'end')
    for (b, cls), y in zip(((0, 's'), (3, 'thin'), (5, 'ghost'), (8, 'cell')), (0, 1, 2, 3)):
        c = curves(61, f'_taper({b}, ba.time)')[0]
        d.path('M' + ' L'.join(f'{X(n + e):.1f} {Y(c[n]):.1f}' for n in range(61) for e in (0, 1)), cls)
        d.path(f'M{x0 + 66 * y} 584 h20', cls)
        d.text(x0 + 24 + 66 * y, 588, FEET[b], 'l', 'start')
    for o in range(6):
        d.text(X(12 * o) + 4, 559, f'C{o + 2}', 'l')

    # The bounce of the contacts, a fragment of 128 samples
    x0, w = 380, 262
    frame(x0, w, 'The bounce when they close', 'two of the eight that the contacts share', 'the level of a wheel, for 2.7 ms')
    X, Y = lambda i: x0 + i / 128 * w, lambda v: 530 - v * 140
    a, b, line = curves(128, 'organ.closing(1)', 'organ.closing(4)', 'organ.opening(1)')
    d.path(plot(list(enumerate(line)), X, Y), 'thin')
    d.path(plot(list(enumerate(a)), X, Y), 's')
    d.path(plot(list(enumerate(b)), X, Y), 'cell')
    d.text(x0 - 6, Y(1) + 4, '1', 'l', 'end')
    d.text(x0 - 6, Y(0) + 4, '0', 'l', 'end')
    for ms in (0, 1, 2):
        d.text(X(48 * ms), 559, f'{ms} ms' if ms else '0', 'l')
    d.path(f'M{x0} 584 h20', 's')
    d.path(f'M{x0 + 30} 584 h20', 'cell')
    d.text(x0 + 56, 588, 'closing', 'l', 'start')
    d.path(f'M{x0 + 130} 584 h20', 'thin')
    d.text(x0 + 156, 588, 'opening: a line', 'l', 'start')

    # The gears against the equal temperament
    x0, w = 706, 262
    frame(x0, w, 'The gears are not quite in tune', 'how far from an equal temperament,', 'in hundredths of a semitone')
    X, Y = lambda n: x0 + (n + 0.5) / 12 * w, lambda c: 459 - c * 12
    names = 'C C# D D# E F F# G G# A A# B'.split()
    d.path(f'M{x0} {Y(0)} h{w}', 'thin')
    for c in (-5, 0, 5):
        d.text(x0 - 6, Y(c) + 4, str(c).replace('-', '\u2212'), 'l', 'end')
    exact = [x[0] for x in curves(1, *(f'organ[gears = 2;].frequency({n + 37})' for n in range(12)))]
    for motor, dx, cls in ((0, -4, 'ic'), (1, 4, 'is')):
        real = [x[0] for x in curves(1, *(f'organ[gears = {motor};].frequency({n + 37})' for n in range(12)))]
        for n in range(12):
            y = Y(1200 * math.log2(real[n] / exact[n]))
            d.add(f'<rect x="{X(n) + dx - 3:.1f}" y="{min(y, Y(0)):.1f}" width="6" height="{abs(y - Y(0)):.1f}" class="{cls}"/>')
        d.add(f'<rect x="{x0 + 110 * motor}" y="578" width="12" height="12" class="{cls}"/>')
        d.text(x0 + 18 + 110 * motor, 588, ('motor of 60 Hz', 'motor of 50 Hz')[motor], 'l', 'start')
    for n in range(0, 12):
        d.text(round(X(n), 1), 559, names[n], 'l')
    d.save('tonewheel-keys.svg')


def rotary():
    d = Drawing(700, 'The rotary speaker',
                'From above: the horn turns in the cabinet between two microphones. Each one hears its mouth straight, and from two walls. At the right, how much of a sound '
                'of 1, 4 and 8 kHz the horn gives in each direction. At the bottom, the speeds of the two rotors when they are sent from slow to fast, and back.')
    d.text(34, 34, 'From above', 'bt', 'start')
    d.text(140, 34, 'the horn; the drum turns under it', 'd', 'start')
    cm, x, y = 3.4, 284, 200                            # points for one centimetre, and the axis
    d.add(f'<rect x="{x - 30 * cm}" y="{y - 38 * cm:.1f}" width="{60 * cm}" height="{76 * cm:.1f}" rx="8" class="box"/>')
    d.text(x, 88, 'the cabinet', 'l')
    d.add(f'<circle cx="{x}" cy="{y}" r="{19.2 * cm:.1f}" class="ghost"/>')
    angle = math.radians(-35)
    mx, my = x + 19.2 * cm * math.cos(angle), y + 19.2 * cm * math.sin(angle)
    d.add(f'<g transform="translate({x} {y}) rotate(-35)"><path d="M-6 -6 Q36 -8 {19.2 * cm:.1f} -24 V24 Q36 8 -6 6 z" class="brass"/><rect x="-56" y="-5" width="48" height="10" class="steel"/></g>')
    d.add(f'<circle cx="{x}" cy="{y}" r="7" class="steel"/>')
    left, right = x - 42 * cm, x + 42 * cm
    for at, name in ((left, 'left'), (right, 'right')):
        d.add(f'<circle cx="{at:.1f}" cy="{y}" r="7" class="ic"/>')
        d.text(round(at, 1), y + 26, name, 't')
    d.arrow((round(mx, 1), round(my, 1)), (round(right - 10, 1), y - 5))
    d.arrow((round(mx, 1), round(my, 1)), (366, 72), (round(right - 6, 1), y - 11), kind='c')
    d.arrow((round(mx, 1), round(my, 1)), (188, 72), (round(left + 6, 1), y - 11), kind='c')
    d.text(right + 14, y - 28, 'the way gets shorter', 'l', 'start')
    d.text(right + 14, y - 13, 'and longer: the pitch moves', 'l', 'start')
    d.path(f'M{x} 340 H{right:.1f}', 'thin', ' marker-start="url(#s)" marker-end="url(#s)"')
    d.text(x + 21 * cm, 356, 'distance, 42 cm', 'k')
    d.path(f'M{x} 214 V340 M{right:.1f} 236 V340', 'thin', ' stroke-dasharray="3 3"')
    d.text(x - 10, 300, 'hornRadius', 'k', 'end')
    d.text(x - 10, 316, '19.2 cm', 'l', 'end')
    d.path(f'M{x} 200 L{x - 19.2 * cm * 0.5:.1f} {y + 19.2 * cm * 0.866:.1f} L{x - 40} 288', 'thin')

    # How the horn radiates, from its five taps
    d.text(664, 34, 'What it gives in each direction', 'bt', 'start')
    cx, cy, radius = 814, 206, 128
    steps = 128
    taps = curves(steps, *(f'tt.radiation({k}, int(ba.time * {16384 // steps}))' for k in range(5)))

    def gain(i, f):
        z = sum(taps[k][i] * complex(math.cos(2 * math.pi * f * k / 22050), -math.sin(2 * math.pi * f * k / 22050)) for k in range(5))
        return abs(z)
    top = max(gain(i, f) for i in range(steps) for f in (1000, 4000, 8000))
    for db in (0, -10, -20):
        d.add(f'<circle cx="{cx}" cy="{cy}" r="{radius * (1 + db / 30):.1f}" class="thin"/>')
    for f, cls in ((1000, 's'), (4000, 'ghost'), (8000, 'cell')):
        level = [max(0, 1 + 20 * math.log10(gain(i, f) / top + 1e-9) / 30) for i in range(steps)]
        peak = max(range(steps), key=lambda i: gain(i, 8000))
        points = [(cx + radius * r * math.cos(2 * math.pi * (i - peak) / steps), cy - radius * r * math.sin(2 * math.pi * (i - peak) / steps)) for i, r in enumerate(level)]
        d.path('M' + ' L'.join(f'{a:.1f} {b:.1f}' for a, b in points) + ' z', cls)
    for db in (0, -10, -20):
        d.text(cx, round(cy + radius * (1 + db / 30) + 4, 1), f'{db} dB'.replace('-', '\u2212'), 'l halo')
    d.text(cx + radius + 8, cy + 4, 'ahead', 'l', 'start')
    for (f, cls), dx in zip((('1 kHz', 's'), ('4 kHz', 'ghost'), ('8 kHz', 'cell')), (0, 90, 180)):
        d.path(f'M{684 + dx} 352 h22', cls)
        d.text(712 + dx, 356, f, 'l', 'start')

    # The speeds: fast from 1 s to 11 s
    d.bands.append('  <rect x="10" y="378" width="980" height="312" rx="10" class="b3"/>')
    d.text(34, 406, 'The speeds of the rotors', 't', 'start')
    d.text(220, 406, 'in turns per minute: fast after one second, slow again after eleven', 'd', 'start')
    every, seconds = 1920, 16
    speed = '1 + (ba.time > 48000) * (ba.time < 528000)'
    turns = curves(48000 * seconds, *(f'rotary[{r} = {speed};].{r}Angle' for r in ('horn', 'drum')), every=every)
    x0, x1, y0, y1 = 70, 962, 640, 430
    X, Y = lambda t: x0 + t / seconds * (x1 - x0), lambda v: y0 - v / 450 * (y0 - y1)
    d.add(f'<rect x="{x0}" y="{y1}" width="{x1 - x0}" height="{y0 - y1}" class="box"/>')
    for v in (0, 100, 200, 300, 400):
        d.text(x0 - 8, round(Y(v) + 4, 1), str(v), 'l', 'end')
    d.path(' '.join(f'M{x0} {Y(v):.1f} h{x1 - x0}' for v in (100, 200, 300, 400)), 'thin', ' opacity="0.35"')
    for t in range(0, seconds + 1, 2):
        d.text(round(X(t), 1), y0 + 16, f'{t} s' if t else '0', 'l')
    for c, cls in zip(turns, ('cell', 's')):
        d.path(plot([(i * every / 48000, ((c[i] - c[i - 1]) % 1) * 48000 / every * 60) for i in range(1, len(c))], X, Y), cls)
    d.text(round(X(2.1), 1), round(Y(370), 1), 'the horn: light', 'l', 'start')
    d.text(round(X(5), 1), round(Y(150), 1), 'the drum: heavy', 'l', 'start')
    d.text(x0, 678, 'hornSlow, hornFast, hornFaster, hornSlower, drumSlow, drumFast, drumFaster, drumSlower', 'k', 'start')
    d.save('tonewheel-rotary.svg')


def library():
    d = Drawing(584, 'The functions and the files of tonewheel.lib',
                'The page runs console.dsp, then amplifier.dsp. The plugin runs organ.dsp, that is the two of them in one program. rotary.dsp is the speaker alone. They call '
                'organ.sound, overdrive, reverb and rotary.cabinet. The scanner and the ways out of the cabinet are moving delays. The gears, the bounces, the filters of the '
                'tube and the directions of the horn are in tonewheeltables.lib.')
    d.band(10, 192, 1, 'Programs')
    d.box(34, 46, 282, 54, 'Web page', 'f:web/organ-engine.js', key=True)
    d.box(364, 46, 282, 54, 'Plugin', 'f:plugin/OrganHost.h', key=True)
    d.box(694, 46, 280, 54, 'Your own', 'an effect for any sound')
    d.box(34, 134, 200, 54, 'console.dsp', 'the keys and the drawbars')
    d.box(264, 134, 200, 54, 'amplifier.dsp', 'all that comes after')
    d.box(494, 134, 200, 54, 'organ.dsp', 'the two, in one program')
    d.box(774, 134, 200, 54, 'rotary.dsp', 'the speaker alone')
    d.arrow((134, 100), (134, 134))
    d.arrow((290, 100), (290, 134))
    d.arrow((594, 100), (594, 134))
    d.arrow((874, 100), (874, 134))
    d.arrow((494, 161), (464, 161))
    d.arrow((544, 134), (544, 117), (204, 117), (204, 134))
    d.band(232, 96, 2, 'Entry points')
    d.box(34, 264, 200, 52, 'organ.sound', 'an environment', key=True)
    d.box(264, 264, 200, 52, 'overdrive', 'the tube')
    d.box(494, 264, 200, 52, 'reverb', 'in mono')
    d.box(774, 264, 200, 52, 'rotary.cabinet', 'an environment', key=True)
    d.arrow((204, 188), (204, 264))
    d.arrow((364, 188), (364, 264))
    d.arrow((364, 217), (834, 217), (834, 264))
    d.arrow((594, 217), (594, 264))
    d.dot(364, 217)
    d.dot(594, 217)
    d.arrow((914, 188), (914, 264))
    d.band(356, 96, 3, 'Parts')
    d.box(144, 388, 290, 52, 'scanner', 'the vibrato and the chorus')
    d.box(604, 388, 300, 52, 'moving', 'the delay of a source that moves')
    d.arrow((189, 316), (189, 388))
    d.arrow((434, 414), (604, 414))
    d.arrow((874, 316), (874, 388))
    d.band(480, 68, 4, 'Data')
    d.box(120, 490, 854, 48, 'The gears, the wheels side by side, the bounces, the filters of the tube, the directions of the horn', 'f:tonewheeltables.lib')
    d.arrow((89, 316), (89, 514), (120, 514))
    d.arrow((450, 316), (450, 490))
    d.arrow((940, 316), (940, 490))
    d.legend(572, ('s', '', 'calls'))
    d.save('tonewheel-library.svg')


DOCS.mkdir(parents=True, exist_ok=True)
model()
keys()
rotary()
library()
