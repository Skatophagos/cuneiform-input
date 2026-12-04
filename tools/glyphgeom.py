"""Shared helpers: load fonts, flatten glyph outlines to polygons."""
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
from fontTools.pens.transformPen import TransformPen
import math
F='sources/fonts/'
FONTS={
 'NA':F+'1d473077-Neo-Assyrian_-_Assurbanipal/Assurbanipal.ttf',
 'OB':F+'33f27fa0-Old_Babylonian_-_Santakku/Santakku.ttf',
 'OBM':F+'33f27fa0-Old_Babylonian_-_Santakku/SantakkuM.ttf',
 'HA':F+'850bc709-Hittite_-_Ullikummi/UllikummiA.ttf',
 'HB':F+'850bc709-Hittite_-_Ullikummi/UllikummiB.ttf',
 'HC':F+'850bc709-Hittite_-_Ullikummi/UllikummiC.ttf',
 'NOTO':F+'e623d14e-noto-sans-cuneiform-cufonfonts/NotoSansCuneiform-Regular.ttf',
 'OPB':F+'b83326ae-Old_Persian/Bisitun.ttf',
 'OPP':F+'b83326ae-Old_Persian/Persepolis.ttf',
 'UG':F+'7a9eac41-UGARITIC3.2_UNICODE.TTF.ttf',
 'UGD':F+'bee3f55a-UGARITIC3-DX57.TTF.ttf',
 'NUG':F+'NotoSansUgaritic-Regular.ttf',
 'NOP':F+'NotoSansOldPersian-Regular.ttf',
}
class FlatPen(BasePen):
    def __init__(self, gs, steps=8):
        super().__init__(gs); self.polys=[]; self.cur=[]; self.steps=steps
    def _moveTo(self,p): self.cur=[p]
    def _lineTo(self,p): self.cur.append(p)
    def _qCurveToOne(self,p1,p2):
        p0=self.cur[-1]
        for i in range(1,self.steps+1):
            t=i/self.steps
            x=(1-t)**2*p0[0]+2*(1-t)*t*p1[0]+t*t*p2[0]
            y=(1-t)**2*p0[1]+2*(1-t)*t*p1[1]+t*t*p2[1]
            self.cur.append((x,y))
    def _curveToOne(self,p1,p2,p3):
        p0=self.cur[-1]
        for i in range(1,self.steps+1):
            t=i/self.steps; mt=1-t
            x=mt**3*p0[0]+3*mt*mt*t*p1[0]+3*mt*t*t*p2[0]+t**3*p3[0]
            y=mt**3*p0[1]+3*mt*mt*t*p1[1]+3*mt*t*t*p2[1]+t**3*p3[1]
            self.cur.append((x,y))
    def _closePath(self):
        if len(self.cur)>2: self.polys.append(self.cur)
        self.cur=[]
    _endPath=_closePath
ORIGINAL=dict(FONTS)      # the published files, as shipped in fonts/
B='build/fonts/'
# what the wedge extractor reads: published glyphs plus the additions from the SVG sets, and the variant-level siblings
FONTS.update({'NA':B+'Assurbanipal.ttf','OB':B+'Santakku.ttf','OBM':B+'SantakkuM.ttf','HA':B+'UllikummiA.ttf','HB':B+'UllikummiB.ttf','HC':B+'UllikummiC.ttf',
 'NA1':B+'Assurbanipal-B.ttf','NA2':B+'Assurbanipal-C.ttf','NA3':B+'Assurbanipal-D.ttf','NA4':B+'Assurbanipal-E.ttf','NA5':B+'Assurbanipal-F.ttf'})
# Esagil is used as published: variants live in the font's own Plane-16 private-use slots (see esagil_split.py)
FONTS['NB']='sources/fonts/Esagil.ttf'
SIBLING={'NB1':'NB','NA1':'NA','NA2':'NA','NA3':'NA','NA4':'NA','NA5':'NA'}   # small variant faces borrow their parent's head size
_cache={}
def load(key):
    if key not in _cache:
        f=TTFont(FONTS[key]); _cache[key]=(f,f.getBestCmap(),f.getGlyphSet())
    return _cache[key]
def polys(key, cp=None, gname=None):
    f,cmap,gs=load(key)
    g=gname or cmap.get(cp)
    if not g: return None
    pen=FlatPen(gs); gs[g].draw(pen)
    return pen.polys
def signed_area(p):
    a=0
    for i in range(len(p)):
        x1,y1=p[i]; x2,y2=p[(i+1)%len(p)]
        a+=x1*y2-x2*y1
    return a/2
