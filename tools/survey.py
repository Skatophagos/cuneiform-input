import sys, math, json, collections
sys.path.insert(0,'tools')
from wedges import *
DIRS=[('r','→ tail right (横, head left)'),('l','← tail left (横 reversed, head right)'),('d','↓ tail down (竖, head top)'),('u','↑ tail up (竖 reversed, head bottom)'),
      ('dn','↘ tail down-right (捺, head top-left)'),('up','↗ tail up-right (提, head bottom-left)'),('dl','↙ tail down-left (撇, head top-right)'),('ul','↖ tail up-left (head bottom-right)')]
res={}
for key in ['NA','OB','HA','HB','HC']:
    m=font_median_area(key); f,cmap,gs=load(key)
    cnt=collections.Counter(); ex=collections.defaultdict(list); wphi=[]; sizes=[]
    for cp in sorted(c for c in cmap if c>=0x12000):
        r=analyse(key,cp=cp,med_area=m)
        if not r: continue
        for w in r['wedges']:
            top=w['d8']; sizes.append(w['size']/m); cnt[top]+=1
            if len(ex[top])<12 and cp not in ex[top]: ex[top].append(cp)
            if top=='W': wphi.append(w['phi'])
    h=collections.Counter(int(p//10)*10 for p in wphi)
    sz=sorted(sizes); n=len(sz)
    res[key]={'counts':dict(cnt),'examples':{k:['%X'%c for c in v] for k,v in ex.items()},'winkel_phi_hist':dict(sorted(h.items())),
              'size_quantiles':[round(sz[int(n*q)],2) for q in (0.05,0.25,0.5,0.75,0.95)], 'small(<0.5 median)':sum(1 for x in sz if x<0.5),'large(>2 median)':sum(1 for x in sz if x>2)}
    print(key, dict(cnt))
json.dump(res,open('build/survey.json','w'),indent=1)
