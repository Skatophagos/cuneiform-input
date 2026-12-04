import os, re, sys, json, collections
ROOT='sources/svg'
SETS={'NA':'Assurbanipal (Neo-Assyrian)','NB':'Esagil (Neo-Babylonian)','OB':'Santakku (Old Babylonian)/Santakku','OBM':'Santakku (Old Babylonian)/SantakkuM',
      'HA':'Ullikummi (Hittite)/UllikummiA','HB':'Ullikummi (Hittite)/UllikummiB','HC':'Ullikummi (Hittite)/UllikummiC','OPB':'OldPersian/Bisitun','OPP':'OldPersian/Persepolis'}
def parse(fn):
    base=fn[:-4]; r={'file':fn,'cps':[],'variant':0,'mzl':None,'name':None,'kind':None}
    m=re.fullmatch(r'u([0-9A-Fa-f]{4,6})(?:\.(\d+))?-(\d+)',base)
    if m:
        cp=int(m.group(1),16); r['cps']=[cp]; r['kind']='pua' if cp>=0xF0000 else 'alt'; r['variant']=int(m.group(2) or 0); r['slot']=int(m.group(3)); return r
    m=re.search(r'MesZL\s*([0-9]+[a-z\']?)?',base)
    if m: r['mzl']=m.group(1)
    m=re.search(r'Variant(?: Form)?\s*(\d+)?\s*$',base)
    if m: r['variant']=int(m.group(1) or 1)
    seq=re.search(r'U\+?([0-9A-F]{5})((?:\+[0-9A-F]{5})+)',base)
    if seq:
        r['cps']=[int(x,16) for x in (seq.group(1)+seq.group(2)).split('+')]; r['kind']='seq'
    else:
        m=re.search(r'\bU\+?([0-9A-F]{5})\b',base)
        if m: r['cps']=[int(m.group(1),16)]; r['kind']='cp'
        else: r['kind']='named'
    m=re.search(r'((?:CUNEIFORM|OLD PERSIAN)[A-Z ]*?(?:SIGN|NUMBER|WORD DIVIDER)[^U]*?)(?:\s+U\+|\s+MesZL|$)',base)
    r['name']=(m.group(1).strip() if m else base)
    return r
if __name__=='__main__':
    out={}
    for k,d in SETS.items():
        recs=[parse(f) for f in sorted(os.listdir(os.path.join(ROOT,d))) if f.endswith('.svg')]
        out[k]=recs
        c=collections.Counter(r['kind'] for r in recs)
        base=set(r['cps'][0] for r in recs if r['kind']=='cp' and not r['variant'])
        var=collections.Counter(r['cps'][0] for r in recs if r['kind']=='cp' and r['variant'])
        print(f"{k:4} files {len(recs):4} kinds {dict(c)} base cps {len(base)} cps-with-variants {len(var)} (max {max(var.values()) if var else 0}) variant files {sum(var.values())}")
        dup=collections.Counter((tuple(r['cps']),r['variant']) for r in recs if r['kind'] in('cp','seq'))
        d2=[k2 for k2,v in dup.items() if v>1]
        if d2: print('     duplicate (cp,variant) keys:',len(d2),[ (hex(a[0]),b) for a,b in d2[:6]])
        nm=[r['file'] for r in recs if r['kind']=='named'][:6]; 
        if nm: print('     named-only e.g.',nm)
    json.dump(out,open('build/svg_index.json','w'))
