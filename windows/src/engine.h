/* Sign lookup for Ṭupšarru on Windows: the same tables and the same ranking as the web app
   (index.html: readingCands, strokeCands, matchStrokes). No Windows calls in here, so it can be
   built and compared against the web app on any machine (test/engtest.c). */
#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>

typedef uint16_t u16;                              /* UTF-16 text, whatever wchar_t is on the build machine */

enum { V_REF, V_OB, V_HIT, V_NA, V_NB, NVAR };     /* script varieties; each has one font */

typedef struct { uint32_t c, n, nk; float common; uint16_t cid; uint8_t kind, flags, vmask, cover; } Sign;
typedef struct { uint32_t key, first, count, seq, len16; } Key;
typedef struct { uint32_t raw; uint16_t sign; uint8_t idx, src; } VItem;
typedef struct { uint16_t sign, npos; uint32_t w, w8, pos; int16_t bb[4]; } Form;
typedef struct { const char *key; uint32_t name; } Det;

extern const int NSIGNS, NCID, NVKEYS, NNKEYS, NDET;
extern const uint16_t W16[];
extern const char A8[];
extern const Sign SIGNS[];
extern const Key VKEYS[], NKEYS[];
extern const VItem VITEMS[];
extern const uint16_t NITEMS[];
extern const Form FORMS[];
extern const int FORM_START[];
extern const int16_t POS[];
extern const Det DETS[];

#define ENG_READ_MAX   72
#define ENG_STROKE_MAX 90
#define ENG_DRAW_MAX   54
#define ENG_CODE       64

typedef struct {
    int sign;                 /* index into SIGNS */
    double score;             /* lower is better */
    const u16 *reading;       /* the value as written in the sign list, or the sign name */
    char code[ENG_CODE];      /* wedge code the glyph was matched on (stroke and draw search) */
} Cand;

typedef struct { char t; double hx, hy, ox, oy; } Stroke;   /* one drawn wedge: kind '1'..'5', head end, other end */

#define SIGN_CH(i)   (W16 + SIGNS[i].c)
#define SIGN_NAME(i) (W16 + SIGNS[i].n)

int eng_reading(int var, const u16 *typed, Cand *out);                 /* out[ENG_READ_MAX]; returns how many */
int eng_strokes(int var, const char *seq, Cand *out);                  /* seq: '1'..'5' and '?'; out[ENG_STROKE_MAX] */
int eng_draw(int var, const Stroke *s, int n, double x0, double y0, double x1, double y1, Cand *out);   /* box of everything drawn; out[ENG_DRAW_MAX] */
Stroke eng_classify(const double *xy, int npts, int *tap);             /* a pointer path -> one wedge */
int eng_covered(int sign, int var);                                    /* does the variety's font draw it */
void eng_pretty(const u16 *typed, u16 *out, int cap);                  /* "szar3" -> "šar₃", for display */
int u16len(const u16 *s);

/* glyph numbers of each sign in each variety's font (glyphs.c): GLY[off] = count, then the glyph numbers; off 0 = the font has no form */
extern const uint16_t GLY[];
extern const uint32_t GLYOFF[];                 /* [variety * NCID + Sign.cid] */
extern const int FONT_UPM[NVAR], FONT_YMIN[NVAR], FONT_YMAX[NVAR];

#endif
