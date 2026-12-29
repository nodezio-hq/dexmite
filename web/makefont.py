"""Turns src/font8x8_basic.h into a web font: python web/makefont.py src/font8x8_basic.h site/dexmite.woff (needs fonttools)"""
import re, sys
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
rows = [[int(v, 16) for v in re.findall(r'0x([0-9A-Fa-f]{2})', m)] for m in re.findall(r'\{((?:\s*0x[0-9A-Fa-f]{2},?){8})\s*\}', open(sys.argv[1], encoding='utf-8').read())]
assert len(rows) == 128
P = 128; names = ['.notdef']; glyphs = {'.notdef': TTGlyphPen(None).glyph()}; cmap = {}
for code in range(32, 127):
    pen = TTGlyphPen(None)
    for y, bits in enumerate(rows[code]):
        x = 0
        while x < 8:
            if not bits >> x & 1: x += 1; continue
            e = x
            while e < 8 and bits >> e & 1: e += 1
            t, b = (7 - y) * P, (6 - y) * P
            pen.moveTo((x * P, b)); pen.lineTo((x * P, t)); pen.lineTo((e * P, t)); pen.lineTo((e * P, b)); pen.closePath(); x = e
    n = 'g%d' % code; names.append(n); glyphs[n] = pen.glyph(); cmap[code] = n
f = FontBuilder(8 * P, isTTF=True); f.setupGlyphOrder(names); f.setupCharacterMap(cmap); f.setupGlyf(glyphs)
f.setupHorizontalMetrics({n: (8 * P, getattr(glyphs[n], 'xMin', 0) or 0) for n in names}); f.setupHorizontalHeader(ascent=7 * P, descent=-P)
f.setupNameTable({'familyName': 'Dexmite', 'styleName': 'Regular'}); f.setupOS2(sTypoAscender=7 * P, sTypoDescender=-P, usWinAscent=7 * P, usWinDescent=P); f.setupPost()
f.font.flavor = 'woff'; f.save(sys.argv[2])
