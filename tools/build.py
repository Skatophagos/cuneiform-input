"""Assemble the IME database (data.js) from OSL, Unicode 18, Vanséveren's PDF sign tables and font analysis."""
import json, re, sys, unicodedata2 as ud
from fontTools.ttLib import TTFont
sys.path.insert(0, 'tools')
from glyphgeom import FONTS, ORIGINAL
D = 'build/'
OUT = sys.argv[1]

SUBS = str.maketrans('₀₁₂₃₄₅₆₇₈₉', '0123456789')

# ---------------------------------------------------------------- fonts / glyph coverage
FONTKEYS = ['NA', 'NAX', 'NA1', 'NA2', 'NA3', 'NA4', 'NA5', 'NB', 'NB1', 'OB', 'OBX', 'OBM', 'OBMX', 'HA', 'HAX', 'HB', 'HBX', 'HC', 'NOTO', 'OPB', 'OPP', 'NUG', 'NOP']
# NAX, OBX … : code points a published face lacks, assembled from the SVG exports into fonts/assembled/<Name>-Additions.
# The app counts them as part of the parent face while its "assembled glyphs" option is on.
ADDITIONS = {'NAX': 'NA', 'OBX': 'OB', 'OBMX': 'OBM', 'HAX': 'HA', 'HBX': 'HB'}
cover = {}
# Esagil ships as published: it maps every cuneiform code point but draws only some of them (the rest are empty
# placeholders), and keeps its variant forms in private-use slots. esagil_pua.py worked out both.
esagil = json.load(open(D + 'esagil_pua.json'))
for k in FONTKEYS:
    if k == 'NB': cover[k] = set(int(h, 16) for h in esagil['base']); continue
    if k == 'NB1': cover[k] = set(int(h, 16) for h in esagil['var']); continue
    cps = lambda path: set(c for c in TTFont(path).getBestCmap() if c >= 0x10000)
    if k in ADDITIONS: cover[k] = cps(FONTS[ADDITIONS[k]]) - cps(ORIGINAL[ADDITIONS[k]]); continue
    cover[k] = cps(ORIGINAL.get(k, FONTS[k]))
glyph = {}
def G(cp):
    h = '%X' % cp
    if h not in glyph: glyph[h] = {'f': [], 's': {}}
    return glyph[h]
for k in FONTKEYS:
    for cp in cover[k]:
        G(cp)['f'].append(k)
for h, slot in esagil['var'].items():
    G(int(h, 16))['a'] = {'NB1': slot}          # draw this form with the private-use code point, in the parent face
for k in ['NA', 'NA1', 'NA2', 'NA3', 'NA4', 'NA5', 'NB', 'NB1', 'OB', 'HA', 'HB', 'HC', 'NOTO']:
    st = json.load(open(D + f'strokes_{k}.json'))
    for h, v in st.items():
        if h in glyph:
            glyph[h]['s'][k] = {'w': ''.join(w[0] for w in v['w']), 'w8': v['w8'], 'p': [[w[1], w[2]] for w in v['w']], 'bb': v['bb']}

# hand-coded stroke codes for the alphabetic/semi-syllabic scripts (verified against the glyphs)
OP_STROKES = {
 0x103A0:'1222',0x103A1:'1122',0x103A2:'5122',0x103A3:'211',0x103A4:'52',0x103A5:'5221',0x103A6:'5111',
 0x103A7:'5522',0x103A8:'1221',0x103A9:'125',0x103AA:'15111',0x103AB:'11222',0x103AC:'2221',0x103AD:'122',
 0x103AE:'11122',0x103AF:'51112',0x103B0:'252',0x103B1:'11122',0x103B2:'112',0x103B3:'255',0x103B4:'115',
 0x103B5:'5511',0x103B6:'1222',0x103B7:'2511',0x103B8:'1151',0x103B9:'251',0x103BA:'12111',0x103BB:'2122',
 0x103BC:'1112',0x103BD:'155',0x103BE:'1112',0x103BF:'2111',0x103C0:'2112',0x103C1:'155',0x103C2:'1122',
 0x103C3:'5115',0x103C8:'111125',0x103C9:'1111111112',0x103CA:'1111111115',0x103CB:'11525',0x103CC:'55552',
 0x103CD:'555522',0x103CE:'1155',0x103CF:'111555',0x103D0:'4',0x103D1:'2',0x103D2:'22',0x103D3:'5',0x103D4:'55',0x103D5:'121'}
UG_STROKES = {
 0x10380:'11',0x10381:'2211',0x10382:'2',0x10383:'222',0x10384:'222111',0x10385:'111',0x10386:'1111',0x10387:'22',
 0x10388:'1255',0x10389:'125',0x1038A:'222222',0x1038B:'111',0x1038C:'522',0x1038D:'222',0x1038E:'12',0x1038F:'52',
 0x10390:'111',0x10391:'115',0x10392:'222',0x10393:'5',0x10394:'11',0x10395:'22',0x10396:'15',0x10397:'11111',
 0x10398:'253',0x10399:'13',0x1039A:'1',0x1039B:'1112',0x1039C:'2221',0x1039D:'2555555',0x1039F:'2'}
UG_W8 = {0x10391:'118', 0x10388:'1255'}   # ZU: Winkelhaken opens left; HOTA as drawn
for cp, code in OP_STROKES.items():
    for k in ('OPB', 'OPP', 'NOP'):
        if cp in cover[k]: G(cp)['s'][k] = {'w': code, 'w8': code}
for cp, code in UG_STROKES.items():
    G(cp)['s']['NUG'] = {'w': code, 'w8': UG_W8.get(cp, code)}

# ---------------------------------------------------------------- OSL entries
osl = json.load(open(D + 'osl.json'))
KEEP = ['MZL', 'ABZ', 'ABZL', 'HZL', 'LAK', 'REC', 'ZATU', 'RSP', 'BAU', 'ELLES', 'PTACE', 'GCSL', 'KWU', 'ASY', 'SYA', 'SLLHA']
entries = []; by_c = {}
def add(e):
    entries.append(e); by_c.setdefault(e['c'], []).append(len(entries) - 1); return e
seen_form = set()
for r in osl:
    if not r['ucun']: continue
    if r['kind'] == 'form':
        # skip forms that merely repeat their parent's encoding and carry nothing new
        key = (r['ucun'], r['name'])
        if key in seen_form: continue
        seen_form.add(key)
    L = {k: '/'.join(v) for k, v in r['lists'].items() if k in KEEP}
    e = {'c': r['ucun'], 'n': r['name'], 'k': 's' if r['kind'] == 'sign' else 'f'}
    if r['parent']: e['p'] = r['parent']
    if r['values']: e['v'] = r['values']
    if r['akk']: e['a'] = r['akk']
    if L: e['L'] = L
    if r['uname'] and len(r['ucun']) == 1: e['u'] = r['uname']
    if r['uage']: e['age'] = r['uage']
    if r['links'].get('eBL'): e['ebl'] = 1
    if r['deprecated']: e['dep'] = 1
    # parent sign entries with same encoding: merge a duplicate form without values into the sign
    if e['k'] == 'f' and e['c'] in by_c and not r['values']:
        tgt = [entries[i] for i in by_c[e['c']] if entries[i]['n'] == r['name']]
        if tgt: continue
    add(e)

# Unicode code points not represented in OSL
for cp in list(range(0x12000, 0x12700)):
    nm = ud.name(chr(cp), None)
    if not nm: continue
    if chr(cp) in by_c: continue
    short = nm.replace('CUNEIFORM SIGN ', '').replace('CUNEIFORM NUMERIC SIGN ', '').replace('CUNEIFORM PUNCTUATION SIGN ', '')
    add({'c': chr(cp), 'n': short, 'k': 'x', 'u': nm, 'age': '18.0' if cp >= 0x12550 else None})

# ---------------------------------------------------------------- Vanséveren PDF tables
def seqs(ucell):
    u = re.sub(r'^[₀-₉]+\s*', '', ucell.strip())
    u = re.sub(r'\(.*?\)', ' ', u)
    u = re.sub(r'\s[₀-₉]+\s', ' ', ' ' + u + ' ')
    out = []
    for alt in u.split():
        parts = alt.split('+')
        if all(re.fullmatch(r'[0-9A-F]{5,6}', p) for p in parts):
            out.append(''.join(chr(int(p, 16)) for p in parts))
    return out
VOW = set('aeiuáéíúàèìù')
def expand_slash(tok):
    parts = tok.split('/')
    if len(parts) == 1: return [tok]
    last = parts[-1]
    if all(len(p) == 1 for p in parts[:-1]) and len(last) > 1:
        tail = last[1:]
        return [p + tail for p in parts[:-1]] + [last]          # a/e/i/uḫ, t/daḫ, d/tan₆
    head = parts[0]
    if len(head) > 1 and all(len(p) <= 2 for p in parts[1:]):
        return [head] + [head[:-len(p)] + p if len(p) == 1 else head[:-1] + p for p in parts[1:]]   # kud/t, ḫas/ṣ/š/z, luḫša/u
    return parts
def expand_vals(cell):
    if not cell: return []
    cell = re.sub(r'\((?:var\.?|cf\.[^)]*|voir[^)]*)\)', '', cell)
    cell = re.sub(r'\([^)]*[^a-zšṣṭḫŋʾ₀-₉ₓ0-9áéíúàèìù ,/()-][^)]*\)', '', cell)   # drop garbled parentheticals
    out = []
    for tok in re.split(r'[,;]\s*', cell):
        tok = tok.strip().strip('.').strip('()').strip()
        if not tok: continue
        if ' ' in tok: tok = tok.split()[0]
        if tok.isupper() or '/' not in tok: cand = [tok]
        else: cand = expand_slash(tok)
        for c in cand:
            c = c.strip('()')
            if not c or re.fullmatch(r'[0-9]+', c): continue
            if len(c) == 1 and c not in VOW: continue            # stray consonants from table layout
            if c not in out: out.append(c)
    return out

VAR = {}  # sequence -> variety -> info
def V(seq, var):
    return VAR.setdefault(seq, {}).setdefault(var, {})
na = json.load(open(D + 'na_pdf.json'))
for r in na['rows']:
    c = [x['a'] for x in r['cells']]
    b, ucell, name, vals = c[0], c[1], c[2], c[4]
    for s in seqs(ucell):
        d = V(s, 'NA'); d['b'] = b; d['nm'] = name
        vv = expand_vals(vals)
        if vv: d.setdefault('v', []).extend(x for x in vv if x not in d.get('v', []))
ob = json.load(open(D + 'ob_pdf.json'))
for r in ob['rows']:
    c = [x['a'] for x in r['cells']]
    if len(c) < 6: continue
    b, ucell, name, vals = c[0], c[1], c[2], c[5]
    hasM = bool(r['cells'][4]['g'].strip() or r['cells'][4]['a'].strip())
    for s in seqs(ucell):
        d = V(s, 'OB'); d['b'] = b; d['nm'] = name
        if hasM: d['m'] = 1
        vv = expand_vals(vals)
        if vv: d.setdefault('v', []).extend(x for x in vv if x not in d.get('v', []))
hit = json.load(open(D + 'hit_pdf.json'))
for r in hit['rows']:
    c = [x['a'] for x in r['cells']]
    if len(c) < 9: continue
    hzl, b, ucell, hv, sv = c[0], c[1], c[2], c[6], c[7]
    forms = ''.join(L for L, i in (('A', 3), ('B', 4), ('C', 5)) if r['cells'][i]['g'].strip() or r['cells'][i]['a'].strip())
    for s in seqs(ucell):
        d = V(s, 'HIT')
        if hzl: d.setdefault('hzl', [])
        if hzl and hzl not in d['hzl']: d['hzl'].append(hzl)
        if b: d['b'] = b
        if forms: d['fm'] = ''.join(sorted(set(d.get('fm', '') + forms)))
        vv = expand_vals(hv)
        if vv: d.setdefault('v', []).extend(x for x in vv if x not in d.get('v', []))
        sm = [x.strip() for x in re.split(r',\s*', re.sub(r'\(.*?\)', '', sv)) if x.strip()]
        if sm: d.setdefault('sum', []).extend(x for x in sm if x not in d.get('sum', []))
        d.setdefault('nm', sv.split(',')[0].strip() if sv else '')

# PUA signs of Ullikummi (Supplementary PUA-B), named after Vanséveren's table
for s, info in VAR.items():
    if len(s) == 1 and ord(s) >= 0x100000 and s not in by_c:
        nm = info.get('HIT', {}).get('nm') or info.get('HIT', {}).get('sum', ['?'])[0]
        add({'c': s, 'n': nm, 'k': 'pua', 'note': 'PUA'})
# sequences known only from the PDFs
for s, info in VAR.items():
    if s in by_c: continue
    nm = (info.get('NA') or info.get('OB') or info.get('HIT') or {}).get('nm', '')
    add({'c': s, 'n': nm or '?', 'k': 'q'})
for s, info in VAR.items():
    for i in by_c.get(s, []):
        entries[i]['V'] = info
        # Borger / HZL numbers from the tables fill gaps in the OSL lists
        L = entries[i].setdefault('L', {})
        for var in ('NA', 'OB'):
            b = info.get(var, {}).get('b')
            if b and re.fullmatch(r'[0-9]+[a-z]?', b) and 'MZL' not in L: L['MZL'] = b
        hz = info.get('HIT', {}).get('hzl')
        if hz and 'HZL' not in L: L['HZL'] = '/'.join(hz)
        if not L: del entries[i]['L']

# MesZL numbers carried in the file names of the SVG glyph sets fill remaining gaps
svgmeta = json.load(open(D + 'svgfonts.json'))
for key in ('NA', 'NB'):
    for h, mz in svgmeta[key]['mzl'].items():
        for i in by_c.get(chr(int(h, 16)), []):
            if entries[i]['k'] == 's' and 'MZL' not in entries[i].get('L', {}):
                entries[i].setdefault('L', {})['MZL'] = mz

# ---------------------------------------------------------------- Old Persian, Ugaritic
OP_TR = {'A':'a','I':'i','U':'u','KA':'ka','KU':'ku','GA':'ga','GU':'gu','XA':'xa','CA':'ca','JA':'ja','JI':'ji','TA':'ta','TU':'tu',
 'DA':'da','DI':'di','DU':'du','THA':'θa','PA':'pa','BA':'ba','FA':'fa','NA':'na','NU':'nu','MA':'ma','MI':'mi','MU':'mu','YA':'ya',
 'VA':'va','VI':'vi','RA':'ra','RU':'ru','LA':'la','SA':'sa','ZA':'za','SHA':'ša','SSA':'ça','HA':'ha',
 'AURAMAZDAA':'AM₁','AURAMAZDAA-2':'AM₂','AURAMAZDAAHA':'AMha','XSHAAYATHIYA':'XŠ','DAHYAAUSH':'DH₁','DAHYAAUSH-2':'DH₂','BAGA':'BG','BUUMISH':'BU'}
OP_EXTRA = {'AURAMAZDAA':['auramazdā'],'AURAMAZDAA-2':['auramazdā'],'AURAMAZDAAHA':['auramazdāha'],'XSHAAYATHIYA':['xšāyaθiya'],
 'DAHYAAUSH':['dahyāuš'],'DAHYAAUSH-2':['dahyāuš'],'BAGA':['baga'],'BUUMISH':['būmiš']}
for cp in range(0x103A0, 0x103E0):
    nm = ud.name(chr(cp), None)
    if not nm: continue
    short = nm.replace('OLD PERSIAN SIGN ', '').replace('OLD PERSIAN ', '')
    if short == 'WORD DIVIDER': v = [':']; n = 'word divider'
    elif short.startswith('NUMBER '):
        num = {'ONE':'1','TWO':'2','TEN':'10','TWENTY':'20','HUNDRED':'100'}[short.split()[1]]; v = [num]; n = num
    else:
        n = OP_TR.get(short, short.lower()); v = [n] + OP_EXTRA.get(short, [])
    add({'c': chr(cp), 'n': n, 'k': 'op', 'u': nm, 'v': v})
UG_TR = {'ALPA':'ʾa','BETA':'b','GAMLA':'g','KHA':'ḫ','DELTA':'d','HO':'h','WO':'w','ZETA':'z','HOTA':'ḥ','TET':'ṭ','YOD':'y','KAF':'k',
 'SHIN':'š','LAMDA':'l','MEM':'m','DHAL':'ḏ','NUN':'n','ZU':'ẓ','SAMKA':'s','AIN':'ʿ','PU':'p','SADE':'ṣ','QOPA':'q','RASHA':'r',
 'THANNA':'ṯ','GHAIN':'ġ','TO':'t','I':'ʾi','U':'ʾu','SSU':'s̀'}
for cp in range(0x10380, 0x103A0):
    nm = ud.name(chr(cp), None)
    if not nm: continue
    short = nm.replace('UGARITIC LETTER ', '').replace('UGARITIC ', '')
    n = 'word divider' if short == 'WORD DIVIDER' else UG_TR[short]
    add({'c': chr(cp), 'n': n, 'k': 'ug', 'u': nm, 'v': [n]})

# ---------------------------------------------------------------- compounds salvaged from the earlier sign finder (Šašková-based)
STOP = set('the but is first nos kš form old mistake correct signs additional vague differently are too meslz x p and or of in see also not sign variant with for to as by on from this that which it be cf var'.split())
html = open('sources/cuneiform_search.html', encoding='utf-8').read()
db = html[html.index('const DB=['):html.index('];\n// Remove duplicate')]
old_added = 0
for ch, uni, name, mz, rd in re.findall(r"\{char:'([^']*)',unicode:'([^']*)',name:'([^']*)',mesZL:([^,]*),readings:(\[[^\]]*\])", db):
    if not uni.strip(): continue
    try: seq = ''.join(chr(int(u[2:], 16)) for u in uni.split())
    except ValueError: continue
    if seq in by_c or len(seq) < 2: continue
    comps = set(x.lower() for x in re.split(r'[.\s×x]+', name) if x)
    vals = []
    for r in json.loads(rd):
        r = r.strip()
        if not r or r in STOP or '.' in r or r in comps or len(r) < 2: continue
        if not re.fullmatch(r"[a-zšṣṭḫŋʾ']+[0-9]*", r): continue
        if r not in vals: vals.append(r)
    e = {'c': seq, 'n': name, 'k': 'w', 'src': 'old'}
    if vals: e['v'] = vals
    if mz.strip().isdigit(): e['L'] = {'MZL': mz.strip()}
    add(e); old_added += 1
print('compounds kept from the earlier file:', old_added)

# forms that share their encoding with a sign: keep only what is specific to the form
sign_cs = set(e['c'] for e in entries if e['k'] == 's')
for e in entries:
    if e['k'] == 'f' and e['c'] in sign_cs:
        for k in ('L', 'V', 'u', 'age', 'ebl'): e.pop(k, None)

# ---------------------------------------------------------------- Unicode names & ages for every single code point
for e in entries:
    if len(e['c']) == 1 and 'u' not in e:
        nm = ud.name(e['c'], None)
        if nm: e['u'] = nm
    if not e.get('age'): e.pop('age', None)
uni = {}
for h, g in glyph.items():
    cp = int(h, 16)
    nm = ud.name(chr(cp), None)
    if nm: g['u'] = nm

out = {'entries': entries, 'glyph': glyph, 'version': {'osl': open(D + '../repos/ogsl/00lib/version.txt').read().strip() if False else 'OSL git 5643df3 (2026-11-03)', 'unicode': ud.unidata_version}}
js = 'window.CUNEI=' + json.dumps(out, ensure_ascii=False, separators=(',', ':')) + ';'
open(OUT, 'w').write(js)
import collections
print('entries', len(entries), collections.Counter(e['k'] for e in entries))
print('glyph records', len(glyph), 'bytes', len(js.encode()))
print('with variety data', sum(1 for e in entries if 'V' in e))
