"""Extract Vanséveren's sign tables (cell-bordered Word tables) from the PDFs into JSON rows."""
import pdfplumber, json, sys, re
SUB=str.maketrans('0123456789x','₀₁₂₃₄₅₆₇₈₉ₓ')
def cluster(vals,tol):
    vals=sorted(vals); out=[]
    for v in vals:
        if out and v-out[-1][-1]<=tol: out[-1].append(v)
        else: out.append([v])
    return [sum(c)/len(c) for c in out]
def cell_text(chars, glyphfont=None):
    if not chars: return ''
    # group into lines by 'top' (subscripts sit lower: use bottom/size aware)
    chars=sorted(chars,key=lambda c:(round(c['top']),c['x0']))
    lines=[]
    for c in sorted(chars,key=lambda c:c['top']):
        base=c['top'] if c['size']>8 else c['top']-4
        for L in lines:
            if abs(L['base']-base)<5: L['chars'].append(c); break
        else: lines.append({'base':base,'chars':[c]})
    out=[]
    for L in sorted(lines,key=lambda L:L['base']):
        cs=sorted(L['chars'],key=lambda c:c['x0']); s=''; prev=None
        for c in cs:
            t=c['text']
            if c['size']<8 and re.fullmatch(r'[0-9x]',t): t=t.translate(SUB)
            if prev is not None and c['x0']-prev['x1']>1.5: s+=' '
            s+=t; prev=c
        out.append(s)
    return ' '.join(out).replace('  ',' ').strip()
def extract(path):
    pdf=pdfplumber.open(path); rows=[]; header=None; notes=[]
    for pi,pg in enumerate(pdf.pages):
        hr=[r for r in pg.rects if r['height']<2 and r['width']>20]
        vr=[r for r in pg.rects if r['width']<2 and r['height']>5]
        if not hr or not vr: 
            continue
        tops=cluster([r['top'] for r in hr],3)
        xs=cluster([r['x0'] for r in vr],6)
        chars=[c for c in pg.chars]
        # header = first row
        cells=[]
        for ri in range(len(tops)-1):
            y0,y1=tops[ri],tops[ri+1]
            row=[]
            for ci in range(len(xs)-1):
                x0,x1=xs[ci],xs[ci+1]
                cc=[c for c in chars if y0<=c['top']+c['height']/2<y1 and x0<=c['x0']+0.5*(c['x1']-c['x0'])<x1]
                glyphs=[c for c in cc if not c['fontname'].split('+')[-1].startswith('Semiramis')]
                txt=[c for c in cc if c['fontname'].split('+')[-1].startswith('Semiramis')]
                row.append({'a':cell_text(cc),'t':cell_text(txt),'g':''.join(c['text'] for c in sorted(glyphs,key=lambda c:c['x0'])),'gf':sorted(set(c['fontname'].split('+')[-1] for c in glyphs))})
            cells.append(row)
        if not cells: continue
        for row in cells:
            if all(not c['t'] and not c['g'] for c in row): continue
            if row[0]['t'] in ('Borger','HZL','Unicode'):
                if header is None: header=[c['t'] for c in row]
                continue
            rows.append({'page':pi+1,'cells':row})
        # text outside the table (notes): chars below the last rule
        below=[c for c in chars if c['top']>tops[-1]+2 and c['fontname'].split('+')[-1].startswith('Semiramis')]
        if below:
            notes.append({'page':pi+1,'after_row':len(rows)-1,'text':cell_text(below)})
        above=[c for c in chars if c['top']<tops[0]-2 and c['fontname'].split('+')[-1].startswith('Semiramis')]
        if above and pi>0:
            notes.append({'page':pi+1,'before_row':None,'text':cell_text(above)})
    return {'header':header,'rows':rows,'notes':notes}
if __name__=='__main__':
    d=extract(sys.argv[1]); json.dump(d,open(sys.argv[2],'w'),ensure_ascii=False,indent=0)
    print(d['header'],len(d['rows']),'rows',len(d['notes']),'notes')
    for r in d['rows'][:12]: print([ (c['t'],c['g']) for c in r['cells']])
