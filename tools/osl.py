"""Parse ORACC OSL (osl.asl, CC0) into a list of sign/form records."""
import re, json, sys
def parse(path):
    recs=[]; cur=None; sign=None; form=None
    def new(kind,name,parent=None):
        return {'kind':kind,'name':name,'parent':parent,'lists':{},'values':[],'akk':[],'ucun':None,'useq':None,'uname':None,'uage':None,'upua':None,'aka':[],'pname':None,'deprecated':False,'notes':[],'links':{},'compoundonly':False,'forms':[]}
    for raw in open(path,encoding='utf-8'):
        line=raw.rstrip('\n')
        if not line.startswith('@'):
            continue
        m=re.match(r'@([a-z]+)(-?)\s*(.*)',line)
        if not m:
            if line.startswith('@@') and form is not None:
                recs.append(form); form=None; cur=sign
            continue
        tag,dash,val=m.group(1),m.group(2),m.group(3).strip()
        if tag in ('sign','compoundonly') or (tag=='lref'):
            if form is not None: recs.append(form); form=None
            if sign is not None: recs.append(sign)
            sign=new('sign',val); sign['deprecated']=bool(dash); sign['compoundonly']=(tag=='compoundonly'); sign['lref']=(tag=='lref'); cur=sign; continue
        if tag=='end':
            if form is not None: recs.append(form); form=None
            if sign is not None: recs.append(sign); sign=None
            cur=None; continue
        if tag=='form':
            if form is not None: recs.append(form)
            if sign is None: continue
            form=new('form',val.split()[0],parent=sign['name']); form['deprecated']=bool(dash); sign['forms'].append(form['name']); cur=form; continue
        if cur is None: continue
        if tag=='list':
            mm=re.match(r'([A-Z]+)0*([0-9].*|[0-9]*)$',val.split()[0])
            if val.startswith('U+'): continue
            if mm: cur['lists'].setdefault(mm.group(1),[]).append(mm.group(2) or val)
        elif tag=='v':
            if dash: continue
            v=val
            if v.startswith('%'):
                lang,_,vv=v.partition(' ')
                cur['akk'].append(vv.strip()); continue
            cur['values'].append(v)
        elif tag=='ucun': cur['ucun']=val
        elif tag=='useq': cur['useq']=val
        elif tag=='uname': cur['uname']=val
        elif tag=='uage': cur['uage']=val
        elif tag=='upua': cur['upua']=val
        elif tag=='aka': cur['aka'].append(val)
        elif tag=='pname': cur['pname']=val
        elif tag=='link':
            parts=val.split()
            if len(parts)>=3: cur['links'][parts[0]]=parts[-1]
        elif tag=='note': cur['notes'].append(val)
    if form is not None: recs.append(form)
    if sign is not None: recs.append(sign)
    return recs
if __name__=='__main__':
    r=parse(sys.argv[1])
    json.dump(r,open(sys.argv[2],'w'),ensure_ascii=False)
    print(len(r),'records;',sum(1 for x in r if x['kind']=='sign'),'signs;',sum(1 for x in r if x['ucun']),'with ucun;',sum(len(x['values']) for x in r),'values')
    import collections
    c=collections.Counter(len(x['ucun']) for x in r if x['ucun']); print('ucun length dist',sorted(c.items())[:10])
