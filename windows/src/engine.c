/* Sign lookup: a port of the web app's readingCands, strokeCands and matchStrokes (index.html).
   The arithmetic is kept in the same order as there, so that both give the same ranking. */
#include "engine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { K_S, K_F, K_W, K_X, K_Q, K_PUA };
enum { SRC_OSL, SRC_AKK, SRC_NA, SRC_OB, SRC_HIT, SRC_SUM };
enum { F_DEP = 1, F_MULTI = 2, F_USABLE = 4 };

/* the period table a variety has values from: bit in Sign.vmask, and the matching source */
static const int VAR_VBIT[NVAR] = { 0, 2, 4, 1, 0 };
static const int VAR_SRC[NVAR]  = { -1, SRC_OB, SRC_HIT, SRC_NA, -1 };

int u16len(const u16 *s) { int n = 0; while (s[n]) n++; return n; }
static int u16eq(const u16 *a, const u16 *b) { while (*a && *a == *b) a++, b++; return *a == *b; }

/* ---------------- normalisation ---------------- */

static u16 lower16(u16 c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c < 0xC0) return c;
    if (c <= 0xDE) return c == 0xD7 ? c : c + 32;
    if (c < 0x100) return c;
    if (c <= 0x137) return (c & 1) ? c : c + 1;
    if (c >= 0x139 && c <= 0x148) return (c & 1) ? c + 1 : c;
    if (c >= 0x14A && c <= 0x177) return (c & 1) ? c : c + 1;
    if (c == 0x178) return 0xFF;
    if (c >= 0x179 && c <= 0x17E) return (c & 1) ? c + 1 : c;
    if (c >= 0x1E00 && c <= 0x1EFF) return (c & 1) ? c : c + 1;
    return c;
}

/* fold(): lower case, subscripts to digits, accents to an index, special letters to ASCII digraphs */
static int fold(const u16 *in, u16 *out, int cap, int *acc) {
    static const struct { u16 c; const char *to; } L[] = {
        { 0x161, "sz" }, { 0x1E63, "s," }, { 0x1E6D, "t," }, { 0x1E2B, "h" }, { 0x14B, "j" }, { 0x11D, "j" }, { 0x15B, "s'" },
        { 0x2BE, "'" }, { 0x2BF, "`" }, { 0x101, "a" }, { 0x113, "e" }, { 0x12B, "i" }, { 0x16B, "u" },
        { 0xE2, "a" }, { 0xEA, "e" }, { 0xEE, "i" }, { 0xFB, "u" }, { 0x1E25, "h" }, { 0x1E93, "z," }, { 0x1E6F, "t_" },
        { 0x1E0F, "d_" }, { 0x121, "g_" }, { 0xD7, "x" }, { 0xB7, "." }, { 0, 0 } };
    int n = 0, i, k; *acc = 0;
    for (i = 0; in[i] && n < cap - 3; i++) {
        u16 c = in[i]; const char *to = 0;
        if (c == 'g' && in[i + 1] == 0x303) { c = 'j'; i++; }
        c = lower16(c);
        if (c >= 0x2080 && c <= 0x2089) { out[n++] = '0' + (c - 0x2080); continue; }
        if (c == 0x2093) { out[n++] = 'x'; continue; }
        switch (c) {
        case 0xE1: out[n++] = 'a'; *acc = 2; continue;  case 0xE9: out[n++] = 'e'; *acc = 2; continue;
        case 0xED: out[n++] = 'i'; *acc = 2; continue;  case 0xFA: out[n++] = 'u'; *acc = 2; continue;
        case 0xE0: out[n++] = 'a'; *acc = 3; continue;  case 0xE8: out[n++] = 'e'; *acc = 3; continue;
        case 0xEC: out[n++] = 'i'; *acc = 3; continue;  case 0xF9: out[n++] = 'u'; *acc = 3; continue;
        }
        for (k = 0; L[k].c; k++) if (L[k].c == c) { to = L[k].to; break; }
        if (to) { while (*to) out[n++] = (u16)*to++; continue; }
        out[n++] = c;
    }
    out[n] = 0;
    for (i = k = 0; i < n; i++) {                                  /* drop editorial marks */
        u16 c = out[i];
        if (c == '?' || c == '!' || c == '*' || c == 0xB0 || c == '#' || c == '[' || c == ']' || c == 0x2E22 || c == 0x2E23
            || c == '<' || c == '>' || c == '{' || c == '}' || c == '|' || c == '"') continue;
        out[k++] = c;
    }
    out[k] = 0;
    return k;
}

typedef struct { u16 b[80]; int blen; int i; int ex; } Query;

static int allowed(u16 c) { return (c >= 'a' && c <= 'z') || c == '\'' || c == '`' || c == ',' || c == '_' || c == ')'; }
static int digit(u16 c) { return c >= '0' && c <= '9'; }

static void split_idx(const u16 *s, int n, int acc, Query *q) {
    int k, all = n > 0;
    for (k = 0; k < n; k++) if (!digit(s[k])) { all = 0; break; }
    memcpy(q->b, s, (n + 1) * sizeof(u16)); q->blen = n; q->i = 1; q->ex = 0;
    if (all) return;
    if (n >= 2 && digit(s[n - 1])) {
        for (k = n; k > 0 && digit(s[k - 1]); k--) ;
        if (k >= 1 && allowed(s[k - 1])) {
            long v = 0; int j;
            for (j = k; j < n; j++) { v = v * 10 + (s[j] - '0'); if (v > 100000) v = 100000; }
            q->b[k] = 0; q->blen = k; q->i = (int)v; q->ex = 1; return;
        }
    } else if (n >= 2 && s[n - 1] == 'x' && allowed(s[n - 2])) {
        q->b[n - 1] = 0; q->blen = n - 1; q->i = 99; q->ex = 1; return;
    }
    if (acc) { q->i = acc; q->ex = 1; }
}

static int is_space(u16 c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0xA0 || c == 0x3000; }

/* normInput(): the typing conventions (s^ sh c = š, g~ = ŋ ...), then fold and split off the index */
static void norm_input(const u16 *raw, Query *q) {
    u16 a[96], f[200]; int n = 0, i, acc, len;
    while (is_space(*raw)) raw++;
    for (i = 0; raw[i] && n < 90; i++) a[n++] = raw[i];
    while (n && is_space(a[n - 1])) n--;
    a[n] = 0;
#define REP2(x, y, to) for (i = len = 0; i < n; i++) { if (a[i] == (x) && a[i + 1] == (y)) { a[len++] = (to); i++; } else a[len++] = a[i]; } n = len; a[n] = 0;
#define REP1(x, to)    for (i = 0; i < n; i++) if (a[i] == (x)) a[i] = (to);
    REP2('s', '^', 0x161) REP2('S', '^', 0x160) REP2('s', 'h', 0x161) REP2('S', 'H', 0x160)
    REP1(0x15F, 0x1E63) REP1(0x163, 0x1E6D)
    REP2('g', '~', 0x14B)
    REP1('c', 0x161) REP1('C', 0x160)
    len = fold(a, f, 200, &acc);
    if (len > 78) { len = 78; f[len] = 0; }
    split_idx(f, len, acc, q);
}

static int name_key(const u16 *name, u16 *out, int cap) {
    u16 a[200], f[400]; int n = 0, i, k, acc, len;
    for (i = 0; name[i] && n < 198; i++) if (name[i] != '|') a[n++] = name[i];
    a[n] = 0;
    len = fold(a, f, 400, &acc);
    for (i = k = 0; i < len && k < cap - 1; i++) if (!is_space(f[i])) out[k++] = f[i];
    out[k] = 0;
    return k;
}

static int to_utf8(const u16 *s, char *o, int cap) {
    int n = 0;
    for (; *s && n < cap - 5; s++) {
        uint32_t c = *s;
        if (c >= 0xD800 && c < 0xDC00 && s[1] >= 0xDC00 && s[1] < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (s[1] - 0xDC00); s++; }
        if (c < 0x80) o[n++] = (char)c;
        else if (c < 0x800) { o[n++] = (char)(0xC0 | c >> 6); o[n++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { o[n++] = (char)(0xE0 | c >> 12); o[n++] = (char)(0x80 | ((c >> 6) & 63)); o[n++] = (char)(0x80 | (c & 63)); }
        else { o[n++] = (char)(0xF0 | c >> 18); o[n++] = (char)(0x80 | ((c >> 12) & 63)); o[n++] = (char)(0x80 | ((c >> 6) & 63)); o[n++] = (char)(0x80 | (c & 63)); }
    }
    o[n] = 0;
    return n;
}

/* ---------------- key tables ---------------- */

static int key_cmp(const char *a, const char *b) { return strcmp(a, b); }

static const Key *key_find(const Key *t, int n, const char *k) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, c = key_cmp(A8 + t[mid].key, k);
        if (!c) return &t[mid];
        if (c < 0) lo = mid + 1; else hi = mid - 1;
    }
    return 0;
}
/* first key that is >= k */
static int key_lower(const Key *t, int n, const char *k) {
    int lo = 0, hi = n;
    while (lo < hi) { int mid = (lo + hi) / 2; if (key_cmp(A8 + t[mid].key, k) < 0) lo = mid + 1; else hi = mid; }
    return lo;
}
static int by_seq(const void *a, const void *b) {
    const Key *x = *(const Key *const *)a, *y = *(const Key *const *)b;
    return x->seq < y->seq ? -1 : x->seq > y->seq;
}
/* keys that start with `k` and are longer than it, in the order the web app's Map holds them */
static int key_prefix(const Key *t, int n, const char *k, unsigned len16, const Key **out, int cap) {
    int i = key_lower(t, n, k), m = 0; size_t kl = strlen(k);
    for (; i < n && !strncmp(A8 + t[i].key, k, kl); i++) if (t[i].len16 > len16 && m < cap) out[m++] = &t[i];
    qsort(out, m, sizeof *out, by_seq);
    return m;
}

/* ---------------- readings ---------------- */

static int usable(const Sign *e, int var) { return (e->flags & F_USABLE) && (e->kind != K_PUA || var == V_HIT); }
int eng_covered(int sign, int var) { return (SIGNS[sign].cover >> var) & 1; }

static double entry_score(int ix, int var) {
    static const double KW[] = { 0, .7, 1.3, .4, .2, .3 };
    const Sign *e = &SIGNS[ix]; double s = 0;
    if (!((e->cover >> var) & 1)) s += 2.5;
    if (e->kind <= K_PUA) s += KW[e->kind];
    if (e->flags & F_DEP) s += 2;
    if (e->flags & F_MULTI) s += .4;
    if (VAR_VBIT[var] && (e->vmask & VAR_VBIT[var])) s -= 1;
    return s - (double)e->common * .55;
}
static double idx_score(int i, int ex, int qi) {
    double d;
    if (ex) { if (i == qi) return 0; d = abs(i - qi); return 6 + (d < 6 ? d : 6) * .3; }
    if (i == 99) return 4.5;
    d = (i - 1) * .55; return d < 5 ? d : 5;
}
static double src_score(int src, int var) {
    if (VAR_SRC[var] >= 0 && src == VAR_SRC[var]) return -1.6;
    if (var == V_HIT && src == SRC_SUM) return -1.5;
    return 0;
}

#define MAXCID 8192
static struct { int ix, seq, gen; double score; const u16 *reading; } g_best[MAXCID];
static int g_order[MAXCID], g_nbest, g_gen;

static void push(int ix, double score, const u16 *reading) {
    int c = SIGNS[ix].cid;
    if (g_best[c].gen != g_gen) { g_best[c].gen = g_gen; g_best[c].seq = g_nbest; g_order[g_nbest++] = c; g_best[c].score = score; g_best[c].ix = ix; g_best[c].reading = reading; }
    else if (score < g_best[c].score) { g_best[c].score = score; g_best[c].ix = ix; g_best[c].reading = reading; }
}
static int by_score(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    if (g_best[x].score < g_best[y].score) return -1;
    if (g_best[x].score > g_best[y].score) return 1;
    return g_best[x].seq - g_best[y].seq;
}

int eng_reading(int var, const u16 *typed, Cand *out) {
    static const Key *pre[8192];
    u16 q0[96], nk[200]; char kb[400], kn[800], kbi[420];
    Query q; int n = 0, i, k, det, upper = 0, m, nklen; const Key *key; const u16 *detName = 0;
    int len = u16len(typed);
    det = len >= 2 && typed[0] == '{' && typed[len - 1] == '}';
    for (i = 0; typed[i] && n < 90; i++) if (typed[i] != '{' && typed[i] != '}') q0[n++] = typed[i];
    q0[n] = 0;
    if (!n || NCID > MAXCID) return 0;
    for (i = 0; i < n; i++) { u16 c = q0[i]; if ((c >= 'A' && c <= 'Z') || c == 0x160 || c == 0x1E62 || c == 0x1E6C || c == 0x1E2A) { upper = 1; break; } }
    if (upper && q0[0] >= 'A' && q0[0] <= 'Z' && q0[1] >= 'a' && q0[1] <= 'z') upper = 0;
    norm_input(q0, &q);
    to_utf8(q.b, kb, sizeof kb);
    if (q.ex) { strcpy(kbi, kb); { char t[16]; int v = q.i, p = 0, j; char r[16]; if (!v) r[p++] = '0'; while (v) { r[p++] = (char)('0' + v % 10); v /= 10; } for (j = 0; j < p; j++) t[j] = r[p - 1 - j]; t[p] = 0; strcat(kbi, t); } }
    else strcpy(kbi, kb);
    if (det) {
        for (i = 0; i < NDET; i++) if (!strcmp(DETS[i].key, kbi)) { detName = W16 + DETS[i].name; break; }
        if (!detName) for (i = 0; i < NDET; i++) if (!strcmp(DETS[i].key, kb)) { detName = W16 + DETS[i].name; break; }
    }
    g_gen++; g_nbest = 0;

    key = key_find(VKEYS, NVKEYS, kb);
    if (key) for (i = 0; i < (int)key->count; i++) {
        const VItem *it = &VITEMS[key->first + i]; const Sign *e = &SIGNS[it->sign]; const char *nk0; double s;
        if (!usable(e, var)) continue;
        s = idx_score(it->idx, q.ex, q.i) + src_score(it->src, var) + entry_score(it->sign, var) + (upper ? 2 : 0);
        nk0 = A8 + e->nk;
        if (!strcmp(nk0, kb) && it->idx == 1 && (!q.ex || q.i == 1)) s -= 1.6;       /* A for "a", NI for "ni" */
        if (q.ex && !strcmp(nk0, kbi) && it->idx == q.i) s -= 1;                      /* LU₂ for "lu2" */
        if (detName && u16eq(SIGN_NAME(it->sign), detName)) s -= 6;
        push(it->sign, s, W16 + it->raw);
    }
    nklen = name_key(q0, nk, 200); to_utf8(nk, kn, sizeof kn);
    key = key_find(NKEYS, NNKEYS, kn);
    if (key) for (i = 0; i < (int)key->count; i++) {
        int ix = NITEMS[key->first + i];
        if (usable(&SIGNS[ix], var)) push(ix, (upper ? -5 : 1.5) + entry_score(ix, var), SIGN_NAME(ix));
    }
    if (g_nbest < 45 && q.blen >= 1) {
        m = key_prefix(VKEYS, NVKEYS, kb, (unsigned)q.blen, pre, 8192);
        for (k = 0; k < m; k++) for (i = 0; i < (int)pre[k]->count; i++) {
            const VItem *it = &VITEMS[pre[k]->first + i];
            if (usable(&SIGNS[it->sign], var))
                push(it->sign, 11 + (double)((int)pre[k]->len16 - q.blen) * .7 + idx_score(it->idx, 0, 0) + src_score(it->src, var) + entry_score(it->sign, var), W16 + it->raw);
        }
    }
    if (upper || g_nbest < 20) {
        m = key_prefix(NKEYS, NNKEYS, kn, (unsigned)nklen, pre, 8192);
        for (k = 0; k < m; k++) for (i = 0; i < (int)pre[k]->count; i++) {
            int ix = NITEMS[pre[k]->first + i];
            if (usable(&SIGNS[ix], var)) push(ix, (upper ? 3 : 14) + (double)((int)pre[k]->len16 - nklen) * .4 + entry_score(ix, var), SIGN_NAME(ix));
        }
    }
    qsort(g_order, g_nbest, sizeof g_order[0], by_score);
    n = g_nbest < ENG_READ_MAX ? g_nbest : ENG_READ_MAX;
    for (i = 0; i < n; i++) { int c = g_order[i]; out[i].sign = g_best[c].ix; out[i].score = g_best[c].score; out[i].reading = g_best[c].reading; out[i].code[0] = 0; }
    return n;
}

/* ---------------- strokes ---------------- */

static void counts(const char *code, int *c) { int i; for (i = 0; i < 10; i++) c[i] = 0; for (; *code; code++) if (*code >= '0' && *code <= '9') c[*code - '0']++; }
static void fold5(const char *in, char *out, int cap) {
    int n = 0;
    for (; *in && n < cap - 1; in++) out[n++] = *in == '7' ? '3' : *in == '8' ? '1' : *in == '9' ? '2' : *in == '0' ? '4' : *in;
    out[n] = 0;
}
static int imin(int a, int b) { return a < b ? a : b; }

/* count-vector distance: exact matches first, then cheap swaps (1-8, 2-9, 3-7, 4-0), then swaps inside the oblique/hook family */
static void cv_dist(const int *qc, const int *cc, int wild, double *miss, double *extra, double *sub) {
    static const int CHEAP[4][2] = { { 1, 8 }, { 2, 9 }, { 3, 7 }, { 4, 0 } }, FAM[5] = { 3, 4, 5, 7, 0 };
    int rq[10], rc[10], k, m, qr = 0, cr = 0, f, mi, ex, w; double s = 0;
    for (k = 0; k < 10; k++) { m = imin(qc[k], cc[k]); rq[k] = qc[k] - m; rc[k] = cc[k] - m; }
    for (k = 0; k < 4; k++) {
        int a = CHEAP[k][0], b = CHEAP[k][1];
        m = imin(rq[a], rc[b]); rq[a] -= m; rc[b] -= m; s += m * .6;
        m = imin(rq[b], rc[a]); rq[b] -= m; rc[a] -= m; s += m * .6;
    }
    for (k = 0; k < 5; k++) { qr += rq[FAM[k]]; cr += rc[FAM[k]]; }
    f = imin(qr, cr); s += f * .9;
    mi = rq[1] + rq[2] + rq[8] + rq[9] + (qr - f); ex = rc[1] + rc[2] + rc[8] + rc[9] + (cr - f);
    w = imin(wild, ex); ex -= w; mi += wild - w;
    *miss = mi; *extra = ex; *sub = s;
}

typedef struct { int form, order; double score; char code[ENG_CODE]; } SC;
static int by_sc(const void *a, const void *b) {
    const SC *x = a, *y = b;
    if (x->score < y->score) return -1;
    if (x->score > y->score) return 1;
    return x->order - y->order;
}
static int prefix_of(const char *seq, const char *code) {
    for (; *seq; seq++, code++) { if (!*code) return 0; if (*seq != '?' && *seq != *code) return 0; }
    return 1;
}
static SC g_sc[4096];
static int g_seen[MAXCID], g_seenGen;

int eng_strokes(int var, const char *seq, Cand *out) {
    int qc[10], cc[10], wild = 0, typed = (int)strlen(seq), i, n = 0, m = 0; const char *p;
    if (!typed) return 0;
    counts(seq, qc); for (p = seq; *p; p++) if (*p == '?') wild++;
    for (i = FORM_START[var]; i < FORM_START[var + 1] && n < 4096; i++) {
        const Form *f = &FORMS[i]; const char *c5 = A8 + f->w; char c8[ENG_CODE]; const char *codes[2]; int k, bk = 0;
        double miss, extra, sub, bm = 0, be = 0, bs = 0, bv = 0, score, cm;
        if (!*c5) continue;
        fold5(A8 + f->w8, c8, ENG_CODE); codes[0] = c5; codes[1] = c8;
        for (k = 0; k < 2; k++) {
            double v;
            counts(codes[k], cc); cv_dist(qc, cc, wild, &miss, &extra, &sub);
            v = miss * 4 + sub * .9 + extra * 1.05;
            if (!k || v < bv) { bv = v; bm = miss; be = extra; bs = sub; bk = k; }
        }
        if (bm > (typed >= 5 ? 1 : 0)) continue;
        score = bm * 4 + bs * .9 + be * 1.05;
        if (prefix_of(seq, codes[bk])) score -= .8;
        cm = SIGNS[f->sign].common; score -= (cm < 3 ? cm : 3) * .45;
        g_sc[n].form = i; g_sc[n].order = n; g_sc[n].score = score;
        strncpy(g_sc[n].code, codes[bk], ENG_CODE - 1); g_sc[n].code[ENG_CODE - 1] = 0;
        n++;
    }
    qsort(g_sc, n, sizeof g_sc[0], by_sc);
    g_seenGen++;
    for (i = 0; i < n && m < ENG_STROKE_MAX; i++) {
        int sign = FORMS[g_sc[i].form].sign, c = SIGNS[sign].cid;
        if (g_seen[c] == g_seenGen) continue;
        g_seen[c] = g_seenGen;
        out[m].sign = sign; out[m].score = g_sc[i].score; out[m].reading = SIGN_NAME(sign); strcpy(out[m].code, g_sc[i].code); m++;
    }
    return m;
}

/* ---------------- drawing ---------------- */

typedef struct { double x, y, w, h, ar; } Box;
/* box used to place wedges: never thinner than a third of its longer side, so a single stroke sits in the middle of it */
static Box norm_box(double x0, double y0, double x1, double y1) {
    Box b; double W = x1 - x0, H = y1 - y0, S = W > H ? W : H;
    if (S < 1e-6) S = 1e-6;
    b.w = W > .35 * S ? W : .35 * S; b.h = H > .35 * S ? H : .35 * S;
    b.x = (x0 + x1) / 2 - b.w / 2; b.y = (y0 + y1) / 2 - b.h / 2; b.ar = log(b.w / b.h);
    return b;
}
static double type_cost(char a, char b) {
    static const struct { char a, b; double c; } T[] = { { '4', '5', .12 }, { '3', '5', .22 }, { '3', '4', .3 }, { '1', '3', .34 }, { '1', '4', .34 },
        { '2', '3', .34 }, { '2', '4', .34 }, { '1', '5', .5 }, { '2', '5', .5 }, { '1', '2', .6 } };
    int i; char t;
    if (a == b) return 0;
    if (a > b) { t = a; a = b; b = t; }
    for (i = 0; i < 10; i++) if (T[i].a == a && T[i].b == b) return T[i].c;
    return .6;
}
#define DN 64
static double g_C[DN][DN];
/* minimum-cost one-to-one assignment (Hungarian method) on the n x n matrix g_C */
static double assign(int n) {
    static double u[DN + 1], v[DN + 1], minv[DN + 1]; static int p[DN + 1], way[DN + 1]; static unsigned char used[DN + 1];
    int i, j, j0, j1, i0; double delta, cur, tot = 0;
    for (j = 0; j <= n; j++) { u[j] = v[j] = 0; p[j] = way[j] = 0; }
    for (i = 1; i <= n; i++) {
        p[0] = i; j0 = 0;
        for (j = 0; j <= n; j++) { minv[j] = INFINITY; used[j] = 0; }
        do {
            used[j0] = 1; i0 = p[j0]; delta = INFINITY; j1 = 0;
            for (j = 1; j <= n; j++) if (!used[j]) {
                cur = g_C[i0 - 1][j - 1] - u[i0] - v[j];
                if (cur < minv[j]) { minv[j] = cur; way[j] = j0; }
                if (minv[j] < delta) { delta = minv[j]; j1 = j; }
            }
            for (j = 0; j <= n; j++) if (used[j]) { u[p[j]] += delta; v[j] -= delta; } else minv[j] -= delta;
            j0 = j1;
        } while (p[j0] != 0);
        do { j1 = way[j0]; p[j0] = p[j1]; j0 = j1; } while (j0);
    }
    for (j = 1; j <= n; j++) tot += g_C[p[j] - 1][j - 1];
    return tot;
}

static const double WB = .4, WH = .6;      /* weight of a wedge's place in the whole sign's box vs among the wedge heads */

int eng_draw(int var, const Stroke *S, int n, double x0, double y0, double x1, double y1, Cand *out) {
    struct { char t; double hx, hy, ox, oy, hx2, hy2; } D[DN];
    Box nb, hb; double a0 = 1e300, b0 = 1e300, a1 = -1e300, b1 = -1e300; const double UNM = .45;
    int i, j, fi, cnt = 0, m = 0;
    if (n < 1 || n > DN) return 0;
    nb = norm_box(x0, y0, x1, y1);
    for (i = 0; i < n; i++) { if (S[i].hx < a0) a0 = S[i].hx; if (S[i].hy < b0) b0 = S[i].hy; if (S[i].hx > a1) a1 = S[i].hx; if (S[i].hy > b1) b1 = S[i].hy; }
    hb = norm_box(a0, b0, a1, b1);
    for (i = 0; i < n; i++) {
        D[i].t = S[i].t;
        D[i].hx = (S[i].hx - nb.x) / nb.w; D[i].hy = (S[i].hy - nb.y) / nb.h; D[i].ox = (S[i].ox - nb.x) / nb.w; D[i].oy = (S[i].oy - nb.y) / nb.h;
        D[i].hx2 = (S[i].hx - hb.x) / hb.w; D[i].hy2 = (S[i].hy - hb.y) / hb.h;
    }
    for (fi = FORM_START[var]; fi < FORM_START[var + 1] && cnt < 4096; fi++) {
        const Form *f = &FORMS[fi]; char t[ENG_CODE]; double gx[DN], gy[DN], gx2[DN], gy2[DN], gar = 0, gar2 = 0, score, cm;
        int gm, N, has = f->npos > 0, d;
        fold5(A8 + f->w, t, ENG_CODE);
        if (has) {
            Box gb = norm_box(f->bb[0], f->bb[1], f->bb[2], f->bb[3]), gh; const int16_t *P = POS + 2 * f->pos;
            double px0 = 1e300, py0 = 1e300, px1 = -1e300, py1 = -1e300;
            gm = f->npos; if (gm > DN) continue;
            for (j = 0; j < gm; j++) { double x = P[2 * j], y = P[2 * j + 1]; if (x < px0) px0 = x; if (y < py0) py0 = y; if (x > px1) px1 = x; if (y > py1) py1 = y; }
            gh = norm_box(px0, py0, px1, py1);
            for (j = 0; j < gm; j++) {
                double x = P[2 * j], y = P[2 * j + 1];
                gx[j] = (x - gb.x) / gb.w; gy[j] = 1 - (y - gb.y) / gb.h; gx2[j] = (x - gh.x) / gh.w; gy2[j] = 1 - (y - gh.y) / gh.h;
            }
            gar = gb.ar; gar2 = gh.ar;
        } else {
            for (i = j = 0; t[i]; i++) if (t[i] != '?') t[j++] = t[i];
            t[j] = 0; gm = j; if (gm > DN) continue;
        }
        if (!gm) continue;
        d = gm > n ? gm - n : n - gm; N = gm > n ? gm : n;
        { int lim = (int)ceil(.34 * N); if (lim < 2) lim = 2; if (d > lim) continue; }
        for (i = 0; i < N; i++) for (j = 0; j < N; j++) {
            double c;
            if (i >= n || j >= gm) { g_C[i][j] = UNM; continue; }
            c = type_cost(D[i].t, t[j]);
            if (has) {
                double d1 = hypot(D[i].hx - gx[j], D[i].hy - gy[j]), d2 = hypot(D[i].ox - gx[j], D[i].oy - gy[j]) + .08;   /* in the sign's box; either end may be the head */
                c += WB * (d1 < d2 ? d1 : d2) + WH * hypot(D[i].hx2 - gx2[j], D[i].hy2 - gy2[j]);                          /* among the heads only */
            } else c += .12;
            g_C[i][j] = c < 2 * UNM ? c : 2 * UNM;
        }
        score = assign(N) / n;
        if (has && n >= 3) score += .12 * (WB * fabs(nb.ar - gar) + WH * fabs(hb.ar - gar2));
        cm = SIGNS[f->sign].common; score -= (cm < 3 ? cm : 3) * .012;
        g_sc[cnt].form = fi; g_sc[cnt].order = cnt; g_sc[cnt].score = score;
        strncpy(g_sc[cnt].code, A8 + f->w, ENG_CODE - 1); g_sc[cnt].code[ENG_CODE - 1] = 0;
        cnt++;
    }
    qsort(g_sc, cnt, sizeof g_sc[0], by_sc);
    g_seenGen++;
    for (i = 0; i < cnt && m < ENG_DRAW_MAX; i++) {
        int sign = FORMS[g_sc[i].form].sign, c = SIGNS[sign].cid;
        if (g_seen[c] == g_seenGen) continue;
        g_seen[c] = g_seenGen;
        out[m].sign = sign; out[m].score = g_sc[i].score; out[m].reading = SIGN_NAME(sign); strcpy(out[m].code, g_sc[i].code); m++;
    }
    return m;
}

/* One pointer path -> one wedge: a line is a wedge (horizontal, vertical or one of the two obliques),
   a bent stroke or a tap is a Winkelhaken. */
Stroke eng_classify(const double *xy, int np, int *tap) {
    Stroke s; double L = 0, ax = xy[0], ay = xy[1], bx = xy[2 * np - 2], by = xy[2 * np - 1], chord, far = 0, dx, dy, T; int i, first;
    for (i = 1; i < np; i++) L += hypot(xy[2 * i] - xy[2 * i - 2], xy[2 * i + 1] - xy[2 * i - 1]);
    if (tap) *tap = 0;
    if (L < 14) { s.t = '5'; s.hx = s.ox = ax; s.hy = s.oy = ay; if (tap) *tap = 1; return s; }
    chord = hypot(bx - ax, by - ay);
    if (chord > 1e-6) for (i = 0; i < np; i++) { double v = fabs((bx - ax) * (ay - xy[2 * i + 1]) - (ax - xy[2 * i]) * (by - ay)) / chord; if (v > far) far = v; }
    if (chord < L * .72 || far > chord * .3) {                        /* a bend: the chevron of a Winkelhaken */
        double cx = 0, cy = 0;
        for (i = 0; i < np; i++) { cx += xy[2 * i]; cy += xy[2 * i + 1]; }
        s.t = '5'; s.hx = s.ox = cx / np; s.hy = s.oy = cy / np; return s;
    }
    dx = bx - ax; dy = by - ay; T = tan(27 * 3.14159265358979323846 / 180);
    s.t = fabs(dy) <= T * fabs(dx) ? '1' : fabs(dx) <= T * fabs(dy) ? '2' : (dx * dy < 0 ? '3' : '4');
    first = s.t == '1' ? ax <= bx : ay <= by;                         /* the usual head end: left for a horizontal, top otherwise */
    if (first) { s.hx = ax; s.hy = ay; s.ox = bx; s.oy = by; } else { s.hx = bx; s.hy = by; s.ox = ax; s.oy = ay; }
    return s;
}

/* "szar3" -> "šar₃": what the typed letters stand for, for the composition line */
void eng_pretty(const u16 *in, u16 *out, int cap) {
    int n = 0, i, len = u16len(in), d;
    for (i = 0; i < len && n < cap - 2; i++) {
        u16 c = in[i], nx = in[i + 1];
        if (c == 's' && (nx == 'z' || nx == 'h' || nx == '^')) { out[n++] = 0x161; i++; }
        else if (c == 'S' && (nx == 'Z' || nx == 'H' || nx == '^')) { out[n++] = 0x160; i++; }
        else if (c == 'c') out[n++] = 0x161;
        else if (c == 'C') out[n++] = 0x160;
        else if (c == 's' && (nx == ',' || nx == '.')) { out[n++] = 0x1E63; i++; }
        else if (c == 'S' && nx == ',') { out[n++] = 0x1E62; i++; }
        else if (c == 't' && (nx == ',' || nx == '.')) { out[n++] = 0x1E6D; i++; }
        else if (c == 'T' && nx == ',') { out[n++] = 0x1E6C; i++; }
        else if (c == 'h') out[n++] = 0x1E2B;
        else if (c == 'H') out[n++] = 0x1E2A;
        else if (c == 'j') out[n++] = 0x14B;
        else out[n++] = c;
    }
    out[n] = 0;
    for (d = n; d > 0 && digit(out[d - 1]); d--) ;                     /* trailing index -> subscript */
    if (d > 0 && d < n && !digit(out[d - 1])) for (i = d; i < n; i++) out[i] = 0x2080 + (out[i] - '0');
    else if (n >= 2 && out[n - 1] == 'x') out[n - 1] = 0x2093;
}
