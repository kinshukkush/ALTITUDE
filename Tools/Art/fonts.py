import sys
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
src, out = sys.argv[1], sys.argv[2]
f = TTFont(src); c = f.getBestCmap(); print('axes', [(a.axisTag, a.minValue, a.maxValue) for a in f['fvar'].axes], {ch: ord(ch) in c for ch in '↑↓←→•·–—°×✓'})
for name, wd, wg in (('Title', 125, 600), ('Menu', 108, 420), ('MenuBold', 108, 520), ('Text', 100, 400), ('Bold', 100, 600)):
    v = instancer.instantiateVariableFont(TTFont(src), {'wdth': wd, 'wght': wg}, inplace=False)
    for r in v['name'].names:
        if r.nameID in (1, 16): r.string = f'Saira {name}'
        elif r.nameID in (4,): r.string = f'Saira {name}'
        elif r.nameID == 6: r.string = f'Saira-{name}'
    v.save(f'{out}/Saira-{name}.ttf'); h = v['hhea']; print(name, h.ascent, h.descent, h.lineGap, v['head'].unitsPerEm)
