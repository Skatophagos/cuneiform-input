/* Dumps the web app's own lookup tables, so that the Windows program uses exactly the same data and can be
   checked against the same answers.   node tools/export_index.js ../index.html build/index.json build/ref.json */
const { chromium } = require('playwright'); const fs = require('fs'), path = require('path');
(async () => {
  const [page, out, refOut] = process.argv.slice(2);
  const b = await chromium.launch(); const ctx = await b.newContext(); await ctx.route(/^https?:/, r => r.abort());
  const p = await ctx.newPage(); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('file://' + path.resolve(page)); await p.waitForTimeout(800);
  const data = await p.evaluate(() => {
    // the Windows program draws with the published fonts only and has no variant faces
    ASM = false; const FK = {REF:'NOTO', OB:'OB', HIT:'HA', NA:'NA', NB:'NB'};
    for (const v of VARS) if (FK[v.id]) { v.variants = undefined; v.strokes = [FK[v.id]]; delete v.styles }
    for (const k in formCache) delete formCache[k]; geomCache.clear();
    const BAD = /[\u0000-￿]|[\u{F0000}-\u{FFFFD}]/u, FONTS = ['NOTO','OB','HA','NA','NB'];
    const signs = E.map((e, ix) => ({c:e.c, n:e.n, nk:nameKey(e.n), k:e.k, dep:e.dep?1:0, common:COMMON[ix], usable:BAD.test(e.c)?0:1,
      vmask:(e.V&&e.V.NA?1:0)|(e.V&&e.V.OB?2:0)|(e.V&&e.V.HIT?4:0), cover:FONTS.map(f=>covered(e.c,f)?1:0)}));
    const vidx = [...VIDX].map(([b, items]) => [b, items.map(it => [it.e, it.i, it.raw, it.src])]);
    const nidx = [...NIDX].map(([k, ixs]) => [k, ixs]);
    const forms = {};
    for (const id of Object.keys(FK)) {
      VAR = VARS.find(v => v.id === id); STYLE = VAR.font;
      forms[id] = strokeForms().map(f => { const s = GL[f.hx].s[f.fk]; return {ix:f.ix, hx:f.hx, w:s.w, w8:s.w8||s.w, p:(s.p&&s.bb&&s.p.length&&s.p.length===s.w.length)?s.p:null, bb:s.bb||null} });
    }
    return {signs, vidx, nidx, forms, det:DET, version:window.CUNEI.version||''};
  });
  fs.writeFileSync(out, JSON.stringify(data));
  console.log('signs', data.signs.length, 'value bases', data.vidx.length, 'names', data.nidx.length, Object.entries(data.forms).map(([k, v]) => k + ':' + v.length).join(' '), 'errors', errs);
  if (refOut) {
    const Q = JSON.parse(fs.readFileSync(path.join(path.dirname(out), 'queries.json'), 'utf8'));
    const ref = await p.evaluate((Q) => {
      const FK = {REF:'NOTO', OB:'OB', HIT:'HA', NA:'NA', NB:'NB'}; const out = {read:{}, stroke:{}, draw:{}};
      for (const id of Object.keys(FK)) {
        VAR = VARS.find(v => v.id === id); STYLE = VAR.font; FINE = false; OVR = {};
        out.read[id] = Q.read.map(q => readingCands(q).map(c => [E[c.ix].c, c.reading, c.score]));
        out.stroke[id] = Q.stroke.map(q => strokeCands(q).map(c => [E[c.ix].c, c.code, c.score]));
        out.draw[id] = Q.draw.map(S => matchStrokes(S.map(s => ({t:s[0], h:[s[1],s[2]], o:[s[3],s[4]], pts:[[s[1],s[2]],[s[3],s[4]]]}))).map(c => [E[c.ix].c, c.code, c.score]));
      }
      return out;
    }, Q);
    fs.writeFileSync(refOut, JSON.stringify(ref)); console.log('reference written');
  }
  await b.close();
})();
