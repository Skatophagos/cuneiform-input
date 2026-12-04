import sys, json, math
sys.path.insert(0,'tools')
from noto_wedges import *
C5={'r':'1','l':'1','d':'2','u':'2','up':'3','dl':'3','dn':'4','ul':'4','W':'5'}
C8={'r':'1','l':'8','d':'2','u':'9','dn':'4','up':'7','dl':'3','ul':'0','W':'5'}
by,u=font(); res={}
for cp in sorted(c for c in by if c>=0x12000):
    r=analyse(cp)
    if r is None or not r['wedges']: continue
    W=[]
    for w in r['wedges']:
        k='W' if w['kind']=='W' else dir8(w['a']); W.append((C5[k],float(w['p'][0]),float(w['p'][1]),C8[k]))
    W.sort(key=lambda t:(round(t[1]/160), -t[2]))
    b=r['bounds']
    res['%X'%cp]={'w':[[c,round(x),round(y)] for c,x,y,d in W],'w8':''.join(d for c,x,y,d in W),'bb':[round(b[0]),round(b[1]),round(b[2]),round(b[3])],'adv':round(r['width']),'boxes':0}
json.dump(res,open(sys.argv[1],'w')); print('NOTO',len(res),'glyphs')
