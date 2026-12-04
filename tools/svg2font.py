"""Assemble fonts from the per-glyph SVG exports of Vanséveren's cuneiform faces.
Outlines are taken as they are (only the y axis is flipped back from SVG to font coordinates).
- for a set that has a published TTF, the code points only the SVG set has go into <Name>-Additions (the published
  font itself ships untouched, next to it); <Name>.ttf here is the two together and is only what the wedge extractor reads;
- variant forms of one code point go into sibling fonts (…-B, …-C, …), same code point, one variant level each;
- Esagil is built whole, but only so that esagil_pua.py can match its outlines against the published font's slots."""
import os, re, sys, json, collections
sys.path.insert(0,'tools')
from fontTools.ttLib import TTFont
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
from fontTools.svgLib.path import parse_path
from svgsurvey import SETS, ROOT, parse
SP=''
F='sources/fonts/'
TTF={'NA':F+'1d473077-Neo-Assyrian_-_Assurbanipal/Assurbanipal.ttf','OB':F+'33f27fa0-Old_Babylonian_-_Santakku/Santakku.ttf','OBM':F+'33f27fa0-Old_Babylonian_-_Santakku/SantakkuM.ttf',
     'HA':F+'850bc709-Hittite_-_Ullikummi/UllikummiA.ttf','HB':F+'850bc709-Hittite_-_Ullikummi/UllikummiB.ttf','HC':F+'850bc709-Hittite_-_Ullikummi/UllikummiC.ttf'}
META={'NA':('Assurbanipal',2048,1536),'OB':('Santakku',1000,800),'OBM':('SantakkuM',1000,800),'HA':('UllikummiA',1000,750),'HB':('UllikummiB',1000,750),'HC':('UllikummiC',1000,750),'NB':('Esagil',1000,750)}
OUT='build/fonts/'; os.makedirs(OUT,exist_ok=True)
def svg_glyph(path, ascent):
    s=open(path,encoding='utf-8',errors='replace').read()
    vb=[float(x) for x in re.search(r'viewBox="([^"]+)"',s).group(1).split()]
    d=re.search(r'\sd="([^"]+)"',s,re.S).group(1)
    pen=TTGlyphPen(None); parse_path(d,TransformPen(pen,(1,0,0,-1,0,ascent)))
    return pen.glyph(), max(1,int(round(vb[2]-21)))
def build(name, upm, ascent, glyphs, path):
    """glyphs: {codepoint: (Glyph, advance)}"""
    order=['.notdef','space']+['u%X'%cp for cp in sorted(glyphs)]
    fb=FontBuilder(upm,isTTF=True); fb.setupGlyphOrder(order)
    cmap={0x20:'space'}; cmap.update({cp:'u%X'%cp for cp in glyphs}); fb.setupCharacterMap(cmap)
    empty=TTGlyphPen(None).glyph()
    g={'.notdef':empty,'space':TTGlyphPen(None).glyph()}; g.update({'u%X'%cp:v[0] for cp,v in glyphs.items()})
    fb.setupGlyf(g)
    adv={'.notdef':upm//2,'space':upm//3}; adv.update({'u%X'%cp:v[1] for cp,v in glyphs.items()})
    glyf=fb.font['glyf']; metrics={}
    for n in order:
        gl=glyf[n]; gl.recalcBounds(glyf); metrics[n]=(adv[n], getattr(gl,'xMin',0) if gl.numberOfContours else 0)
    fb.setupHorizontalMetrics(metrics)
    fb.setupHorizontalHeader(ascent=ascent,descent=-(upm-ascent))
    fb.setupNameTable({'familyName':name,'styleName':'Regular'})
    fb.setupOS2(sTypoAscender=ascent,sTypoDescender=-(upm-ascent),usWinAscent=ascent,usWinDescent=upm-ascent)
    fb.setupPost(); fb.setupDummyDSIG() if False else None
    fb.save(path)
report={}
for key,(name,upm,ascent) in META.items():
    recs=[parse(f) for f in sorted(os.listdir(os.path.join(ROOT,SETS[key]))) if f.endswith('.svg')]
    for r in recs:
        # five Ullikummi files carry a misspelt name (letter O for zero)
        m=re.fullmatch(r'u+([0-9A-F]{4})O-(\d+)\.svg',r['file'])
        if m: r['cps']=[int(m.group(2))]; r['kind']='cp'
    base={}; variants=collections.defaultdict(list)
    for r in recs:
        if r['kind'] not in('cp','pua') or len(r['cps'])!=1: continue
        cp=r['cps'][0]
        if r['kind']=='pua' and key!='HA': continue          # unnamed private-use extras: nothing to look them up by
        if not r['variant'] and cp not in base: base[cp]=r
        else: variants[cp].append(r)
    for cp in list(variants):                                  # a sign that only exists as a "variant" file still needs a base form
        if cp not in base and not (key in TTF and cp in TTFont(TTF[key]).getBestCmap()):
            lst=sorted(variants[cp],key=lambda r:(r['variant'],r['file'])); base[cp]=lst[0]; variants[cp]=lst[1:]
            if not variants[cp]: del variants[cp]
    glyphs={}; from_svg=0; added={}
    if key in TTF:
        f=TTFont(TTF[key]); cm=f.getBestCmap(); gs=f.getGlyphSet()
        for cp,gn in cm.items():
            if cp<0x10000: continue
            pen=TTGlyphPen(None); gs[gn].draw(pen); glyphs[cp]=(pen.glyph(), f['hmtx'][gn][0])
    for cp,r in base.items():
        if cp in glyphs: continue
        glyphs[cp]=added[cp]=svg_glyph(os.path.join(ROOT,SETS[key],r['file']),ascent); from_svg+=1
    build(name,upm,ascent,glyphs,OUT+name+'.ttf')
    if key in TTF and added: build(name+'-Additions',upm,ascent,added,OUT+name+'-Additions.ttf')
    report[key]={'font':name,'code_points':len(glyphs),'added_from_svg':from_svg,'variants':{}}
    # variant levels
    maxlev=max((len(v) for v in variants.values()),default=0)
    for lev in range(1,maxlev+1):
        gl={}
        for cp,lst in variants.items():
            lst=sorted(lst,key=lambda r:(r['variant'],r['file']))
            if len(lst)>=lev and cp in glyphs: gl[cp]=svg_glyph(os.path.join(ROOT,SETS[key],lst[lev-1]['file']),ascent)
        if not gl: continue
        vname=name+'ABCDEFG'[lev] if key in('NA','NB') else name+'V%d'%lev
        vname=name+'-'+'ABCDEFG'[lev]
        build(vname,upm,ascent,gl,OUT+vname+'.ttf'); report[key]['variants'][vname]=len(gl)
    report[key]['mzl']={('%X'%r['cps'][0]):r['mzl'] for r in recs if r['kind']=='cp' and r['mzl'] and len(r['cps'])==1}
json.dump(report,open('build/svgfonts.json','w'),indent=1)
for k,v in report.items(): print(k,{a:b for a,b in v.items() if a!='mzl'})
