"""The C lookup must give what the web app gives: same signs, same order, same scores.
   Needs build/index.json, build/queries.json, build/ref.json (tools/export_index.js) and build/engtest (see build.sh)."""
import json, subprocess, sys, os
B = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'build')
d = json.load(open(B + '/index.json', encoding='utf8')); q = json.load(open(B + '/queries.json', encoding='utf8')); ref = json.load(open(B + '/ref.json', encoding='utf8'))
VARS = ['REF', 'OB', 'HIT', 'NA', 'NB']; lines = []; meta = []
for vi, v in enumerate(VARS):
    for i, s in enumerate(q['read']): lines.append('R %d %s' % (vi, s)); meta.append(('read', v, i, s))
    for i, s in enumerate(q['stroke']): lines.append('S %d %s' % (vi, s)); meta.append(('stroke', v, i, s))
    for i, S in enumerate(q['draw']): lines.append('D %d %d %s' % (vi, len(S), ' '.join('%s %r %r %r %r' % tuple(x) for x in S))); meta.append(('draw', v, i, '%d strokes' % len(S)))
out = subprocess.run([B + '/engtest'], input='\n'.join(lines) + '\n', capture_output=True, text=True, encoding='utf8').stdout.split('\n')
bad = 0; n = 0; worst = 0.0; shown = 0
for (kind, v, i, s), line in zip(meta, out):
    f = line.split('\t'); got = [x.split('\x1f') for x in f[1:]]
    exp = ref[kind][v][i]; n += 1
    g = [(d['signs'][int(a)]['c'], (r if kind == 'read' else c), float(sc)) for a, sc, c, r in got]
    e = [(c, r, sc) for c, r, sc in exp]
    same = len(g) == len(e) and all(a[0] == b[0] and a[1] == b[1] and abs(a[2] - b[2]) < 1e-9 for a, b in zip(g, e))
    if not same and len(g) == len(e) and sorted(x[0] for x in g) == sorted(x[0] for x in e):
        # the same signs with the same scores, two equal-scored neighbours swapped by rounding
        ge = {x[0]: x for x in e}; same = all(abs(a[2] - ge[a[0]][2]) < 1e-9 and a[1] == ge[a[0]][1] for a in g) and all(abs(a[2] - b[2]) < 1e-9 for a, b in zip(g, e))
    if same: worst = max([worst] + [abs(a[2] - b[2]) for a, b in zip(g, e)])
    else:
        bad += 1
        if shown < 12:
            shown += 1; k = next((j for j, (a, b) in enumerate(zip(g, e)) if a[0] != b[0] or a[1] != b[1] or abs(a[2] - b[2]) >= 1e-9), min(len(g), len(e)))
            print('✗', kind, v, repr(s), 'len', len(g), len(e), 'first difference at', k, '\n   got', g[k:k + 3], '\n   exp', e[k:k + 3])
print('—— %d queries, %d differ; largest score difference among the rest %.2g' % (n, bad, worst))
sys.exit(1 if bad else 0)
