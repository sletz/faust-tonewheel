#!/usr/bin/env python3
"""Writes a copy of LordOfTheRinks.jsfx without its approximations, for the tests.

  python3 scripts/tap_jsfx.py LordOfTheRinks.jsfx COPY.jsfx

setBfree is written to be fast on a small computer: a wheel is a wave table whose size is a whole number of samples, the
scanner has 2048 places, what is under -96 dB is left out. The port does not do so. With this copy, the tests tell these
approximations from an error. The script fails when a line that it changes is not found.
"""
import sys

source, copy = sys.argv[1:]
text = open(source, encoding='utf-8').read()


def replace(old, new, times=1):
    global text
    assert text.count(old) == times, (text.count(old), old)
    text = text.replace(old, new)


# A wheel is a sine at its own frequency, and not a table, with a noise of one bit, that starts again
start = text.index('function run_ins(')
end = text.index('\n);', start)
text = text[:start] + '''function run_ins(w, env, gs, gv, gp, ns, nv, np) local(k, s, e) (
  k = 0;
  loop(FS,
    s = o_att[w] * sin(2 * $pi * (o_pos[w] + k) * o_freq[w] / srate);
    e = env ? env[k] : 0;
    swl[k] += s * (gs + e * (ns - gs));
    vibb[k] += s * (gv + e * (nv - gv));
    prc[k] += s * (gp + e * (np - gp));
    k += 1;
  );
  o_pos[w] += FS;''' + text[end:]
# The contact of a wheel is its own, and does not depend on the wheels that sound already
replace('(i & 7) * FS', '(w & 7) * FS', 2)
# No crosstalk is too weak
replace('contribFloor = 0.0000158;', 'contribFloor = 0;')
# The scanner goes round without steps, and as far at any rate
replace('statorIncrement = floor(((vibHz * 2048) / srate) * 65536.0);', 'statorIncrement = ((vibHz * 2048) / srate) * 65536.0;')
replace('j = ((outPos << 16) + offsetTable[stator >> 16]) & 67108863;\n    h = j >> 16;',
        'j = (1 + vib_depth * (1 + sin(2 * $pi * stator / 134217728))) * srate / 48000 + outPos;\n    h = floor(j) & 1023;')
replace('f = fnorm * (j & 65535);', 'f = j - floor(j);')
replace('stator = (stator + statorIncrement) & 134217727;', 'stator += statorIncrement; stator >= 134217728 ? stator -= 134217728;')
replace('s == 1 ? offsetTable = off1T : s == 2 ? offsetTable = off2T : s == 3 ? offsetTable = off3T;',
        's == 1 ? vib_depth = vib1Amp : s == 2 ? vib_depth = vib2Amp : s == 3 ? vib_depth = vib3Amp;')
replace('function vib_reset() ( offsetTable = off3T;', 'function vib_reset() ( vib_depth = vib3Amp;')
open(copy, 'w', encoding='utf-8').write(text)
