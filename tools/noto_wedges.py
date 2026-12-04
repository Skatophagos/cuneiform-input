"""Wedge extraction for Noto Sans Cuneiform (merged, geometric outlines).
Every Noto wedge is the same tapered spike: a shallow concave back edge between two sharp head corners, and a short flat tail tip.
A Winkelhaken is a chevron with two such tips and no back edge. We find tips and backs on the merged outline and pair them."""
import math, sys
import numpy as np
import ufoLib2
from shapely.geometry import Polygon, Point
from shapely.prepared import prep
UFO='sources/noto-cuneiform/sources/NotoSansCuneiform-Regular.ufo'
_font=None
PARTIAL_MIN=13
def font():
    global _font
    if _font is None:
        u=ufoLib2.Font.open(UFO); _font=({c:g for g in u for c in g.unicodes},u)
    return _font
def segments(contour):
    pts=list(contour); n=len(pts)
    if n<2: return []
    # rotate so that we start right after an on-curve point
    start=next(i for i,p in enumerate(pts) if p.type is not None)
    pts=pts[start+1:]+pts[:start+1]
    segs=[]; prev=np.array([pts[-1].x,pts[-1].y],float); ctrl=[]
    for p in pts:
        q=np.array([p.x,p.y],float)
        if p.type is None: ctrl.append(q); continue
        if p.type=='line' or not ctrl: segs.append(('L',prev,None,None,q))
        elif len(ctrl)==2: segs.append(('C',prev,ctrl[0],ctrl[1],q))
        else: segs.append(('C',prev,ctrl[0],ctrl[-1],q))
        prev=q; ctrl=[]
    # merging leaves 1–3 unit steps where two shapes met exactly; drop them so the neighbours join directly
    out=[]
    for sg in segs:
        if sg[0]=='L' and np.hypot(*(sg[4]-sg[1]))<4: continue
        out.append(sg)
    if len(out)>=2:
        fixed=[]
        for i,sg in enumerate(out):
            start=out[i-1][4]
            fixed.append((sg[0],start,sg[2],sg[3],sg[4]))
        out=fixed
    return out
def t_start(s):
    k,p0,c1,c2,p3=s
    for q in ((c1,c2,p3) if k=='C' else (p3,)):
        v=q-p0
        if np.hypot(*v)>1e-6: return v/np.hypot(*v)
    return np.array([1.0,0])
def t_end(s):
    k,p0,c1,c2,p3=s
    for q in ((c2,c1,p0) if k=='C' else (p0,)):
        v=p3-q
        if np.hypot(*v)>1e-6: return v/np.hypot(*v)
    return np.array([1.0,0])
def flat(s,n=10):
    k,p0,c1,c2,p3=s
    if k=='L': return [tuple(p3)]
    out=[]
    for i in range(1,n+1):
        t=i/n; mt=1-t
        out.append(tuple(mt**3*p0+3*mt*mt*t*c1+3*mt*t*t*c2+t**3*p3))
    return out
def seglen(s):
    pts=[tuple(s[1])]+flat(s,6); return sum(math.hypot(pts[i+1][0]-pts[i][0],pts[i+1][1]-pts[i][1]) for i in range(len(pts)-1))
def cross2(a,b): return float(a[0]*b[1]-a[1]*b[0])
def ang(v): return math.degrees(math.atan2(v[1],v[0]))
def adiff(a,b): return abs((a-b+180)%360-180)
def analyse(cp, debug=False):
    by,u=font(); g=by.get(cp)
    if g is None or not len(g.contours): return None
    cons=[segments(c) for c in g.contours]; cons=[c for c in cons if len(c)>=2 and sum(len(flat(sg)) for sg in c)>=3]
    ink=None
    for segs in cons:
        P=Polygon([p for s in segs for p in flat(s)])
        if not P.is_valid: P=P.buffer(0)
        ink=P if ink is None else ink.symmetric_difference(P)
    if ink is None or ink.is_empty: return None
    pin=prep(ink); inside=lambda q: pin.contains(Point(float(q[0]),float(q[1])))
    tips=[]; heads=[]; apexes=[]; concave=[]
    for segs in cons:
        n=len(segs)
        left=0
        for s in segs[:8]:
            pts=[tuple(s[1])]+flat(s,4); h=len(pts)//2
            m=np.array(pts[h]); t=np.array(pts[min(h+1,len(pts)-1)])-np.array(pts[h-1]); t=t/(np.hypot(*t)+1e-9); nl=np.array([-t[1],t[0]])
            left+= 1 if inside(m+3*nl) else -1 if inside(m-3*nl) else 0
        sgn=1 if left>=0 else -1
        turn=[]   # signed turn at the start point of segment i; positive = convex for the ink
        for i in range(n):
            tin=t_end(segs[i-1]); tout=t_start(segs[i])
            turn.append(sgn*math.degrees(math.atan2(cross2(tin,tout),float(np.dot(tin,tout)))))
        for i in range(n):
            if turn[i]<=-50: concave.append(segs[i][1])
        # ---- tail tips
        tipseg=set()
        for i,s in enumerate(segs):
            k,p0,c1,c2,p3=s
            if k!='L': continue
            v=p3-p0; L=np.hypot(*v)
            if not (5<=L<=48): continue
            d=sgn*np.array([v[1],-v[0]])/L
            prv=segs[i-1]; nxt=segs[(i+1)%n]
            if turn[i]>=55 and turn[(i+1)%n]>=55 and adiff(ang(t_end(prv)),ang(d))<35 and adiff(ang(t_start(nxt)),ang(-d))<35 and min(seglen(prv),seglen(nxt))>=0.6*L:
                tips.append(dict(p=(p0+p3)/2,d=d,w=L,a=ang(d))); tipseg.add(i)
        # ---- smooth runs between corners
        corners=[i for i in range(n) if abs(turn[i])>=18]
        if not corners: continue
        runs=[]
        for ci,i in enumerate(corners):
            e=corners[(ci+1)%len(corners)]
            js=[]; j=i
            while True:
                js.append(j); j=(j+1)%n
                if j==e: break
            runs.append((i,e,js))
        runinfo={}
        for (i,e,js) in runs:
            if any(segs[j][0]!='C' for j in js) or len(js)>3: continue
            length=sum(seglen(segs[j]) for j in js)
            t0=t_start(segs[js[0]]); t1=t_end(segs[js[-1]])
            phi=sgn*math.degrees(math.atan2(cross2(t0,t1),float(np.dot(t0,t1))))
            runinfo[i]=dict(len=length,phi=phi,kappa=abs(phi)/max(length,1e-6),js=js,e=e)
        for ci,(i,e,js) in enumerate(runs):
            ri=runinfo.get(i)
            if ri is None: continue
            length,phi=ri['len'],ri['phi']
            A=segs[js[0]][1]; B=segs[js[-1]][4]; ch=B-A; c=np.hypot(*ch)
            if c<16 or ((i-1)%n in tipseg) or (e in tipseg): continue
            full = turn[i]>=60 and turn[e]>=60
            # a head back: short, clearly curved, bowing into the ink. A piece of a tail side can look similar on a
            # small wedge, so where a head corner is visible the back must be the more curved of the two edges there.
            ok = (14<=length<=345) and ((full and -36<=phi<=-10 and ri['kappa']>=0.055) or ((not full) and -36<=phi<=-5 and ri['kappa']>=0.085))
            if not ok: continue
            rp=runinfo.get(runs[ci-1][0]); rn=runinfo.get(runs[(ci+1)%len(runs)][0])
            if turn[i]>=60 and rp and rp['phi']<0 and rp['kappa']>=1.5*ri['kappa']: continue
            if turn[e]>=60 and rn and rn['phi']<0 and rn['kappa']>=1.5*ri['kappa']: continue
            a_=sgn*np.array([-ch[1],ch[0]])/c
            pts=[q for j in js for q in flat(segs[j],8)]
            mid=np.array(pts[len(pts)//2-1])
            if inside(mid+4*a_) and not inside((A+B)/2-3*a_):
                if not full:
                    # behind a real back the wedge runs on for several head-widths; across a tail side it is only as deep as the wedge is wide
                    # (a partly hidden back gives a slightly tilted axis, so probe a small fan and keep the deepest)
                    best_run=0; step=max(3.0,length/12)
                    for tilt in (-14,0,14):
                        ca,sa=math.cos(math.radians(tilt)),math.sin(math.radians(tilt)); dv=np.array([a_[0]*ca-a_[1]*sa,a_[0]*sa+a_[1]*ca])
                        run=0; q=mid.copy()
                        while run<4*length+40:
                            q=q+dv*step
                            if not inside(q): break
                            run+=step
                        best_run=max(best_run,run)
                    if best_run<2.0*length: continue
                heads.append(dict(p=mid,d=a_,c=c,a=ang(a_),A=A,B=B,full=full,phi=abs(phi),tA=t_start(segs[js[0]]),tB=t_end(segs[js[-1]])))
        # ---- Winkelhaken apex: a convex right-angle corner between two long, nearly straight edges
        for ci,(i,e,js) in enumerate(runs):
            if not (72<=turn[i]<=106): continue
            prev=runs[ci-1]
            ri=runinfo.get(i); rp=runinfo.get(prev[0])
            if ri is None or rp is None: continue
            if (i in tipseg) or ((i-1)%n in tipseg): continue
            if ri['kappa']<0.05 and rp['kappa']<0.05 and ri['len']>=55 and rp['len']>=55:
                P0=segs[i][1]; bis=t_start(segs[i])-t_end(segs[i-1]); nb=np.hypot(*bis)
                if nb<1e-6: continue
                bis=bis/nb
                apexes.append(dict(p=P0,d=bis,a=ang(bis),arm=min(ri['len'],rp['len'])))
    # ---- merge pieces of one head split by an overlapping wedge
    heads.sort(key=lambda h:-h['c']); merged=[]
    def same_arc(m,h):
        # two pieces of one back, cut by a stroke crossing the head: the curve carries on smoothly across the gap
        for (P,tP),(Q,tQ) in (((m['B'],m['tB']),(h['A'],h['tA'])),((h['B'],h['tB']),(m['A'],m['tA']))):
            gap=Q-P; g_=np.hypot(*gap)
            if g_<4 or g_>170: continue
            if adiff(ang(tP),ang(tQ))<=13 and adiff(ang(gap),ang(tP))<=22: return True
        return False
    for h in heads:
        dup=False
        for m in merged:
            if adiff(m['a'],h['a'])<=26 and not (m['full'] or h['full']) and same_arc(m,h):
                m['c']=np.hypot(*(m['p']-h['p']))+0.5*(m['c']+h['c']); m['p']=(m['p']+h['p'])/2; m['phi']+=h['phi']; m['joined']=True
                dd=m['d']+h['d']; m['d']=dd/np.hypot(*dd); m['a']=ang(m['d']); dup=True; break
        if not dup: merged.append(dict(h))
    # a lone partial back must show most of its curve; two joined pieces may each be short
    heads=[h for h in merged if h['full'] or h['phi']>=(10.5 if h.get('joined') else PARTIAL_MIN)]
    # ---- pair tips with the head behind them on the same axis
    used_t=set(); wedges=[]
    for h in heads:
        best=None
        for j,t in enumerate(tips):
            if j in used_t or adiff(t['a'],h['a'])>13: continue
            r=t['p']-h['p']; along=float(np.dot(r,h['d'])); perp=abs(cross2(h['d'],r))
            if along<0.5*h['c'] or perp>0.55*h['c']+18: continue
            if best is None or along<best[0]: best=(along,j)
        if best: used_t.add(best[1]); wedges.append(dict(kind='wedge',a=tips[best[1]]['a'],p=h['p'],size=h['c'],src='head+tip'))
        else: wedges.append(dict(kind='wedge',a=h['a'],p=h['p'],size=h['c'],src='head'))
    free=[t for j,t in enumerate(tips) if j not in used_t]
    # ---- Winkelhaken from two free tips that mirror each other
    usedf=set(); cand=[]; ws=[]
    for i in range(len(free)):
        for j in range(i+1,len(free)):
            t1,t2=free[i],free[j]; between=adiff(t1['a'],t2['a'])
            if not (96<=between<=122): continue
            b_=t1['d']+t2['d']; b_=b_/np.hypot(*b_)
            r=t2['p']-t1['p']; dist=np.hypot(*r)
            if dist<60 or abs(float(np.dot(r/dist,b_)))>0.2: continue
            if float(np.dot(t1['d'],-r))<0 or float(np.dot(t2['d'],r))<0: continue
            apex=(t1['p']+t2['p'])/2 - b_*(dist/2)/math.tan(math.radians(between/2))
            cand.append((dist,i,j,b_,apex))
    for dist,i,j,b_,apex in sorted(cand,key=lambda c:c[0]):
        if i in usedf or j in usedf: continue
        usedf.update((i,j)); ws.append(dict(kind='W',a=ang(b_),p=apex,size=dist,src='tips'))
    # ---- Winkelhaken from an apex whose arm ends are hidden
    for ap in apexes:
        if any(np.hypot(*(w['p']-ap['p']))<=0.3*w['size']+30 for w in ws): continue
        ok=False
        for q in concave:
            r=q-ap['p']; dist=np.hypot(*r)
            if 40<=dist<=280 and adiff(ang(r),ap['a'])<=9: ok=True; break
        if ok: ws.append(dict(kind='W',a=ap['a'],p=ap['p'],size=ap['arm'],src='apex'))
    wedges+=ws
    for j,t in enumerate(free):
        if j in usedf: continue
        # a free tip that is the visible arm of an apex Winkelhaken is not a wedge of its own
        arm=False
        for w in ws:
            if w['src']!='apex': continue
            r=t['p']-w['p']; dist=np.hypot(*r)
            if dist>20 and adiff(ang(r),t['a'])<=16 and 30<=adiff(t['a'],w['a'])<=70: arm=True; break
        if not arm: wedges.append(dict(kind='wedge',a=t['a'],p=t['p']-t['d']*min(8*t['w'],200),size=None,tip=t['p'],src='tip'))
    return dict(wedges=wedges,ntips=len(tips),nheads=len(heads),width=g.width,bounds=ink.bounds)
def dir8(a):
    a=(a+180)%360-180
    return 'r' if abs(a)<22.5 else 'l' if abs(a)>157.5 else 'd' if -112.5<=a<-67.5 else 'u' if 67.5<=a<112.5 else 'dn' if -67.5<=a<-22.5 else 'up' if 22.5<=a<67.5 else 'dl' if -157.5<=a<-112.5 else 'ul'
if __name__=='__main__':
    for c in sys.argv[1].split(','):
        r=analyse(int(c,16))
        print(c, None if r is None else ([(w['kind'][0], round(w['a']), w['src']) for w in r['wedges']], 'tips',r['ntips'],'heads',r['nheads']))
