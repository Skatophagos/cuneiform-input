/* Runs the lookup on queries from stdin and prints the answers; engine_check.py compares them with the web app's.
   Lines:  R <var> <query>   S <var> <wedge keys>   D <var> <n> {<t> <hx> <hy> <ox> <oy>}  */
#include "../src/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void to16(const char *s, u16 *o) {
    const unsigned char *p = (const unsigned char *)s; int n = 0;
    while (*p) { unsigned c = *p++;
        if (c >= 0xF0) { c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63); p += 3; c -= 0x10000; o[n++] = 0xD800 + (c >> 10); o[n++] = 0xDC00 + (c & 1023); continue; }
        if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
        else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p += 1; }
        o[n++] = (u16)c; }
    o[n] = 0;
}
static void put8(const u16 *s) {
    for (; *s; s++) { unsigned c = *s;
        if (c >= 0xD800 && c < 0xDC00) { c = 0x10000 + ((c - 0xD800) << 10) + (s[1] - 0xDC00); s++; }
        if (c < 0x80) putchar(c); else if (c < 0x800) { putchar(0xC0 | c >> 6); putchar(0x80 | (c & 63)); }
        else if (c < 0x10000) { putchar(0xE0 | c >> 12); putchar(0x80 | ((c >> 6) & 63)); putchar(0x80 | (c & 63)); }
        else { putchar(0xF0 | c >> 18); putchar(0x80 | ((c >> 12) & 63)); putchar(0x80 | ((c >> 6) & 63)); putchar(0x80 | (c & 63)); } }
}
int main(void) {
    static char line[65536]; static Cand out[128];
    while (fgets(line, sizeof line, stdin)) {
        int n = 0, i, var = line[2] - '0'; char *arg = line + 4; size_t l = strlen(line);
        while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        if (line[0] == 'R') { u16 q[400]; to16(arg, q); n = eng_reading(var, q, out); }
        else if (line[0] == 'S') n = eng_strokes(var, arg, out);
        else if (line[0] == 'D') {
            Stroke S[64]; int k = (int)strtol(arg, &arg, 10); double x0 = 1e300, y0 = 1e300, x1 = -1e300, y1 = -1e300;
            for (i = 0; i < k; i++) {
                while (*arg == ' ') arg++;
                S[i].t = *arg++; S[i].hx = strtod(arg, &arg); S[i].hy = strtod(arg, &arg); S[i].ox = strtod(arg, &arg); S[i].oy = strtod(arg, &arg);
#define B(x, y) if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
                B(S[i].hx, S[i].hy) B(S[i].ox, S[i].oy)
            }
            n = eng_draw(var, S, k, x0, y0, x1, y1, out);
        }
        printf("%d", n);
        for (i = 0; i < n; i++) { printf("\t%d\x1f%.17g\x1f%s\x1f", out[i].sign, out[i].score, out[i].code); put8(out[i].reading); }
        putchar('\n');
    }
    return 0;
}
