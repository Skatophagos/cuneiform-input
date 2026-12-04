"""Wedge (stroke) extraction from Vanséveren-style fonts, where every wedge head carries a small triangular counter."""
import sys, math
sys.path.insert(0,'tools')
from glyphgeom import *
import numpy as np
from PIL import Image, ImageDraw
from shapely.geometry import Polygon

RES=640  # raster size of the glyph box (longest side)

def raster(polylist, T, W, H):
    wind=np.zeros((H,W),dtype=np.int16)
    for p,a in polylist:
        im=Image.new('L',(W,H),0); ImageDraw.Draw(im).polygon([T(x,y) for x,y in p],fill=1)
        wind+= (1 if a>0 else -1)*np.array(im,dtype=np.int16)
    return wind!=0

def tri_corners(pts):
    P=np.array(pts)
    # hull
    from shapely.geometry import MultiPoint
    hull=np.array(MultiPoint([tuple(q) for q in P]).convex_hull.exterior.coords)[:-1]
    if len(hull)<3: return None
    # 3 points maximizing area (hull is small)
    best=None;ba=-1;n=len(hull)
    if n>40:
        idx=np.linspace(0,n-1,40).astype(int); hull=hull[idx]; n=40
    for i in range(n):
        for j in range(i+1,n):
            v=hull[j]-hull[i]
            cr=np.abs(v[0]*(hull[:,1]-hull[i,1])-v[1]*(hull[:,0]-hull[i,0]))
            k=int(np.argmax(cr))
            if cr[k]>ba: ba=cr[k]; best=(i,j,k)
    return hull[list(best)]

def classify_angle(th):
    th=(th+180)%360-180
    if -22.5<=th<22.5: return 'H'
    if -67.5<=th<-22.5: return 'DS'   # head top-left, tail down-right  "\" 
    if -112.5<=th<-67.5: return 'V'
    if -157.5<=th<-112.5: return 'DA'  # head top-right, tail down-left "/"
    if 22.5<=th<67.5: return 'DA'      # head bottom-left, tail up-right "/"
    if 67.5<=th<112.5: return 'VU'     # inverted vertical
    if 112.5<=th<157.5: return 'DS'    # head bottom-right tail up-left "\"
    return 'HR'                        # reversed horizontal

def analyse(key, cp=None, gname=None, debug=False, med_area=None):
    ps=polys(key,cp=cp,gname=gname)
    if not ps: return None
    areas=[signed_area(p) for p in ps]
    osign=1 if max(areas,key=abs)>0 else -1
    xs=[x for p in ps for x,y in p]; ys=[y for p in ps for x,y in p]
    minx,maxx,miny,maxy=min(xs),max(xs),min(ys),max(ys)
    sc=(RES-1)/max(maxx-minx,maxy-miny,1)
    W=int((maxx-minx)*sc)+3; H=int((maxy-miny)*sc)+3
    T=lambda x,y:((x-minx)*sc+1,(maxy-y)*sc+1)
    holes=[(i,p,abs(a)) for i,(p,a) in enumerate(zip(ps,areas)) if (a>0)!=(osign>0)]
    heads=[]; boxes=[]
    for i,p,a in holes:
        if med_area and not (0.2*med_area<=a<=3.2*med_area):
            boxes.append(i); continue
        P=Polygon(p)
        if not P.is_valid: P=P.buffer(0)
        if P.is_empty or P.convex_hull.area==0: continue
        if a/P.convex_hull.area<0.75: boxes.append(i); continue
        heads.append((i,p,a))
    # ink raster, plus ink with head triangles filled
    ink=raster([(p,a) for p,a in zip(ps,areas)],T,W,H)
    filled=ink.copy()
    for i,p,a in heads:
        im=Image.new('L',(W,H),0); ImageDraw.Draw(im).polygon([T(x,y) for x,y in p],fill=1); filled|=np.array(im,bool)
    res=[]
    def ray(cen,deg,size):
        u=np.array([math.cos(math.radians(deg)),-math.sin(math.radians(deg))])
        q=cen.copy(); L=0; gap=0
        while True:
            q=q+u; L+=1
            xi,yi=int(round(q[0])),int(round(q[1]))
            if not(0<=xi<W and 0<=yi<H): break
            if filled[yi,xi]: gap=0
            else:
                gap+=1
                if gap>2: L-=gap; break
        return L/size
    for i,p,a in heads:
        C=tri_corners([T(x,y) for x,y in p])
        if C is None: continue
        cen=C.mean(0); size=math.sqrt(a)*sc
        angs=[math.degrees(math.atan2(-(c-cen)[1],(c-cen)[0])) for c in C]
        z=sum(complex(math.cos(math.radians(3*a)),math.sin(math.radians(3*a))) for a in angs)
        phi=(math.degrees(math.atan2(z.imag,z.real))/3)%120
        inner=[]
        for k in range(3):
            v1=C[(k+1)%3]-C[k]; v2=C[(k+2)%3]-C[k]
            inner.append(math.degrees(math.acos(np.clip(np.dot(v1,v2)/(np.linalg.norm(v1)*np.linalg.norm(v2)+1e-9),-1,1))))
        srt=sorted(range(3),key=lambda k:inner[k]); amin=inner[srt[0]]; gap=inner[srt[1]]-amin
        tha=angs[srt[0]]
        prof={d:ray(cen,d,size) for d in range(-180,180,5)}
        def mx(lo,hi): return max(v for d,v in prof.items() if lo<=d<=hi)
        A_r=mx(-15,15); A_d=mx(-105,-75); A_up=mx(15,75); A_dn=mx(-75,-15); A_dl=mx(-165,-105); A_l=max(mx(165,175),mx(-180,-165)); A_u=mx(75,105); A_ul=mx(105,165)
        how=''
        # 8 tail directions. The apex (sharpest corner) of the head triangle points down the tail; use it when clear,
        # otherwise the longest run of ink from the head.
        A8={'r':A_r,'l':A_l,'d':A_d,'u':A_u,'dn':A_dn,'up':A_up,'dl':A_dl,'ul':A_ul}
        def dir_of(deg):
            deg=(deg+180)%360-180
            return 'r' if abs(deg)<22.5 else 'l' if abs(deg)>157.5 else 'd' if -112.5<=deg<-67.5 else 'u' if 67.5<=deg<112.5 else 'dn' if -67.5<=deg<-22.5 else 'up' if 22.5<=deg<67.5 else 'dl' if -157.5<=deg<-112.5 else 'ul'
        clearapex = gap>=4 and amin<=55.5
        s8=sorted(A8.items(),key=lambda kv:-kv[1]); top8,v8=s8[0]; v8b=s8[1][1]
        apex8 = dir_of(tha) if clearapex else None
        if apex8 and A8[apex8]>=2.5 and not (top8!=apex8 and v8>=1.8*A8[apex8] and v8>=6):
            d8=apex8; how='apex'
        elif v8>=4.5 and v8>=1.3*v8b:
            d8=top8; how='arm'
            if d8 in ('up','dn','dl','ul') and 55<=phi<=100 and v8<6.5 and A_dn>=3 and A_up>=2.5: d8='W'; how='arm-hook'
        elif A_up>=2.5 and A_dn>=2.5 and max(A_up,A_dn)<1.6*min(A_up,A_dn):
            d8='W'; how='hook'
        elif v8<4.5:
            d8='W'; how='short'
        else:
            d8=top8; how='arm-weak'
        # 5-class code (what a reader counts): the earlier, hook-first rule, kept so Gottstein-style counting still matches
        arms={'H':A_r,'V':A_d,'DA':max(A_up,A_dl),'DS':A_dn}
        top=max(arms,key=arms.get); srtv=sorted(arms.values(),reverse=True)
        apexcls = 'H' if (clearapex and abs(tha)<25) else 'V' if (clearapex and abs(tha+90)<25) else None
        if apexcls and not (top!=apexcls and arms[top]>=1.8*arms[apexcls] and arms[top]>=6):
            typ=apexcls
        elif srtv[0]>=4.5 and srtv[0]>=1.3*srtv[1]:
            typ=top
            if top=='DA' and A_dn>=3 and A_up<6.5 and A_up<1.6*A_dn: typ='W'
        elif A_up>=2.5 and A_dn>=2.5 and max(A_up,A_dn)<1.6*min(A_up,A_dn):
            typ='W'
        elif srtv[0]<4.5:
            typ='W'
        else:
            typ=top
        res.append(dict(type=typ,d8=d8,how=how,amin=round(amin,1),gap=round(gap,1),tha=round(tha),
                        A=dict(r=round(A_r,1),d=round(A_d,1),up=round(A_up,1),dn=round(A_dn,1),dl=round(A_dl,1),l=round(A_l,1),u=round(A_u,1),ul=round(A_ul,1)),phi=round(phi),angs=[round(a) for a in angs],
                        head=((cen[0])/sc+minx, maxy-(cen[1])/sc), size=a))
    return dict(wedges=res, boxes=len(boxes), contours=len(ps))

def font_median_area(key):
    key=SIBLING.get(key,key)
    f,cmap,gs=load(key); A=[]
    for cp,g in cmap.items():
        if cp<0x1000: continue
        ps=polys(key,gname=g)
        if not ps: continue
        areas=[signed_area(p) for p in ps]; osign=1 if max(areas,key=abs)>0 else -1
        for p,a in zip(ps,areas):
            if (a>0)!=(osign>0) and abs(a)>1: A.append(abs(a))
    A=np.array(A); lo,hi=np.percentile(A,[5,80])
    # mode of the log histogram
    h,e=np.histogram(np.log10(A[(A>=lo)&(A<=hi)]),bins=30)
    return 10**((e[np.argmax(h)]+e[np.argmax(h)+1])/2)

if __name__=='__main__':
    key=sys.argv[1]; m=font_median_area(key); print('median head area',round(m))
    for c in sys.argv[2].split(','):
        r=analyse(key,cp=int(c,16),med_area=m)
        if r is None: print(c,'missing'); continue
        print(c, ''.join(w['type'][0] if w['type']!='DA' and w['type']!='DS' else ('/' if w['type']=='DA' else '\\') for w in r['wedges']), [ (w['type'],w['theta'],w['L']) for w in r['wedges']], 'boxes',r['boxes'])
