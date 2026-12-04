"""Esagil is shipped as published. Its variant forms sit in Plane-16 private-use slots (U+100000…) with no
names in the font, so this script finds out which slot belongs to which sign: the per-glyph SVG exports of the
same font carry the sign's code point in their file names, and their outlines agree with the font's to within
a rounding unit. It then splits the wedge extraction (run on the whole font) into the base and variant sets.

  python3 esagil_pua.py         -> data/esagil_pua.json, data/strokes_NB.json, data/strokes_NB1.json
"""
import json
from fontTools.ttLib import TTFont
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.areaPen import AreaPen

ORIG = 'sources/fonts/Esagil.ttf'
SVG_BASE = 'build/fonts/Esagil.ttf'       # assembled from the SVG exports by svg2font.py: base forms
SVG_VAR = 'build/fonts/Esagil-B.ttf'      # ... and the files marked "Variant Form"
D = 'build/'


def sig(font, gname):
    gs = font.getGlyphSet(); g = gs[gname]
    bp = BoundsPen(gs); g.draw(bp)
    if bp.bounds is None: return None
    ap = AreaPen(gs); g.draw(ap)
    x0, y0, x1, y1 = bp.bounds
    return {'w': x1 - x0, 'h': y1 - y0, 'a': abs(ap.value), 'n': font['glyf'][gname].numberOfContours}


def close(a, b):
    return bool(a and b and a['n'] == b['n'] and abs(a['w'] - b['w']) <= 2.5 and abs(a['h'] - b['h']) <= 2.5
                and abs(a['a'] - b['a']) <= 0.004 * max(a['a'], b['a']) + 30)


O = TTFont(ORIG); ocm = O.getBestCmap()
osig = {c: sig(O, g) for c, g in ocm.items()}
base = sorted(c for c, s in osig.items() if s and 0x12000 <= c < 0x12550)      # code points the font really draws
slots = {c: s for c, s in osig.items() if s and c >= 0x100000}

var = {}; notes = []
for label, path in (('base', SVG_BASE), ('variant', SVG_VAR)):
    F = TTFont(path)
    for c, g in sorted(F.getBestCmap().items()):
        if c < 0x12000: continue
        s = sig(F, g)
        if label == 'base' and close(s, osig.get(c)): continue                 # same glyph at the same code point
        hit = [p for p, so in slots.items() if close(s, so)]
        if len(hit) == 1 and c not in var:
            var[c] = hit[0]
            if label == 'base': notes.append('U+%X: only form is in slot U+%X' % (c, hit[0]))
        elif label == 'variant' and close(s, osig.get(c)):
            notes.append('U+%X: the file marked variant is the font\'s base glyph' % c)
        else:
            notes.append('U+%X %s: %d slot matches' % (c, label, len(hit)))
assert len(set(var.values())) == len(var)
rest = sorted(set(slots) - set(var.values()))
json.dump({'base': ['%X' % c for c in base], 'var': {'%X' % c: '%X' % p for c, p in sorted(var.items())},
           'unassigned': ['%X' % c for c in rest]}, open(D + 'esagil_pua.json', 'w'), indent=0)
print('drawn code points', len(base), '| variant slots assigned', len(var), '| slots left', len(rest), ['%X' % c for c in rest])
for n in notes: print(' ', n)

raw = json.load(open(D + 'strokes_NBraw.json'))
nb = {h: v for h, v in raw.items() if int(h, 16) < 0x100000}
nb1 = {'%X' % c: raw['%X' % p] for c, p in var.items() if '%X' % p in raw}
json.dump(nb, open(D + 'strokes_NB.json', 'w')); json.dump(nb1, open(D + 'strokes_NB1.json', 'w'))
print('strokes: base', len(nb), 'variants', len(nb1))
