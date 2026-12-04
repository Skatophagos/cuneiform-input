import sys, json, math
sys.path.insert(0,'tools')
from wedges import *
CODE={'H':'1','V':'2','DA':'3','DS':'4','W':'5'}
D8={'r':'1','l':'8','d':'2','u':'9','dn':'4','up':'7','dl':'3','ul':'0','W':'5'}
key=sys.argv[1]; out=sys.argv[2]
m=font_median_area(key); f,cmap,gs=load(key); upm=f['head'].unitsPerEm; k=1000/upm
res={}
cps=sorted(c for c in cmap if c>=0x12000)
for cp in cps:
    try:
        r=analyse(key,cp=cp,med_area=m)
    except Exception as e:
        print('ERR',hex(cp),e); continue
    if r is None: continue
    ps=polys(key,cp); xs=[x for p in ps for x,y in p]; ys=[y for p in ps for x,y in p]
    hs=math.sqrt(m)
    W=[(CODE[w['type']], w['head'][0], w['head'][1], D8[w['d8']]) for w in r['wedges']]
    # positional order: left->right; within a column (|dx|<1.5 head) top->bottom
    W.sort(key=lambda t:(round(t[1]/(1.5*hs)), -t[2]))
    res['%X'%cp]={'w':[[c,round(x*k),round(y*k)] for c,x,y,d in W],'w8':''.join(d for c,x,y,d in W),'bb':[round(min(xs)*k),round(min(ys)*k),round(max(xs)*k),round(max(ys)*k)],'adv':round(f['hmtx'][cmap[cp]][0]*k),'boxes':r['boxes']}
json.dump(res,open(out,'w'))
print(key,len(res),'glyphs; zero-wedge:',sum(1 for v in res.values() if not v['w']))
