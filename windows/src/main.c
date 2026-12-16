/* Ṭupšarru for Windows - type cuneiform in any program: by reading, by counting wedges, or by drawing.
   A small panel shows the candidates; the chosen sign is typed into the program in front.
   Built on ToneKey (github.com/Skatophagos/chinese-tonekey): same per-program switch, shortcut and tray.
   Nothing that is typed is stored or sent anywhere: the program holds only the sign being composed, in memory. */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <imm.h>
#include <stdlib.h>
#include <wchar.h>
#include <math.h>
#include "engine.h"
#include "lang.h"
#include "resource.h"

#define APP_CLASS   L"TupsarruMain"              /* the installer looks for this name */
#define PANEL_CLASS L"TupsarruPanel"
#define TOAST_CLASS L"TupsarruToast"
#define SEG_CLASS   L"TupsarruTabs"
#define REG_KEY     L"Software\\Tupsarru"
#define REG_APPS    L"Software\\Tupsarru\\Apps"
#define REG_RUN     L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define RUN_NAME    L"Tupsarru"
#define MAGIC       ((ULONG_PTR)0x54757073)      /* marks our own keystrokes */

enum { WM_TP_TRAY = WM_APP + 1, WM_TP_SHOW, WM_TP_PICK, WM_TP_REFRESH, WM_TP_QUIT = WM_APP + 9, WM_TP_SET, WM_TP_REHOOK };   /* WM_TP_SET: wParam 0 = way of typing, 1 = script; lParam = which (used by the tests) */
enum { ID_SEG = 100, ID_CHANGE, ID_MODE, ID_VAR, ID_FONTDIR, ID_AUTORUN, IDM_TOGGLE = 200, IDM_SHOW, IDM_AUTORUN, IDM_EXIT };
enum { M_READ, M_STROKE, M_DRAW, NMODE };

static HINSTANCE g_inst;
static HWND g_main, g_panel, g_seg, g_segMode, g_segVar, g_change, g_fontBtn, g_auto, g_toast, g_lastFocus;
static HICON g_icOn, g_icOff;
static HFONT g_fTitle, g_fBody, g_fBold, g_fToast, g_fKey, g_fKeyB, g_fSmall, g_fTab[NLANG];
static HFONT g_fTitleL, g_fBodyL, g_fBoldL;           /* the same sizes in Segoe UI, for letters the Chinese fonts lack */
static UINT g_dpi = 96, g_taskbarMsg;
static DWORD g_hookTid;
static int g_lang, g_done;
static volatile LONG g_cap;                      /* waiting for the user to press a new shortcut */
static wchar_t g_lastApp[MAX_PATH];              /* last real program in front */
static wchar_t g_toastText[200];

static const wchar_t *T(int id) { return TR[id][g_lang]; }
static int S(int v) { return MulDiv(v, g_dpi, 96); }
static int imax(int a, int b) { return a > b ? a : b; }
static int imin(int a, int b) { return a < b ? a : b; }

static int reg_get(const wchar_t *name, DWORD *v) {
    DWORD cb = sizeof *v;
    return !RegGetValueW(HKEY_CURRENT_USER, REG_KEY, name, RRF_RT_REG_DWORD, NULL, v, &cb);
}
static void reg_set(const wchar_t *name, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, REG_KEY, name, REG_DWORD, &v, sizeof v); }

/* ---------------- which programs are switched on ---------------- */

/* Off everywhere until the user presses the shortcut in a program; then remembered per program. */
static CRITICAL_SECTION g_cs;
typedef struct { wchar_t exe[128]; int on; } AppState;
static AppState g_apps[200];
static int g_nApps;
static volatile LONG g_appsGen;

/* Browsers are where passwords get typed: their switch is forgotten when the program closes. */
static const wchar_t *const BROWSERS[] = { L"chrome.exe", L"msedge.exe", L"firefox.exe", L"brave.exe",
    L"opera.exe", L"vivaldi.exe", L"iexplore.exe", L"arc.exe", 0 };

static int is_browser(const wchar_t *s) { int i; for (i = 0; BROWSERS[i]; i++) if (!wcscmp(BROWSERS[i], s)) return 1; return 0; }

static void nice_name(const wchar_t *exe, wchar_t *out, int cap) {
    int i;
    for (i = 0; NICE[i][0]; i++) if (!wcscmp(NICE[i][0], exe)) { lstrcpynW(out, NICE[i][1 + g_lang], cap); return; }
    lstrcpynW(out, exe, cap);
    i = lstrlenW(out);
    if (i > 4 && !wcscmp(out + i - 4, L".exe")) out[i - 4] = 0;
    CharUpperBuffW(out, 1);
}

static int find_app(const wchar_t *exe) { int i; for (i = 0; i < g_nApps; i++) if (!wcscmp(g_apps[i].exe, exe)) return i; return -1; }

static int app_on(const wchar_t *exe) {
    int i, r;
    if (!exe[0]) return 0;
    EnterCriticalSection(&g_cs);
    i = find_app(exe);
    r = i >= 0 && g_apps[i].on;
    LeaveCriticalSection(&g_cs);
    return r;
}

static void set_app(const wchar_t *exe, int on, int save) {
    int i;
    EnterCriticalSection(&g_cs);
    i = find_app(exe);
    if (i < 0 && g_nApps < (int)ARRAYSIZE(g_apps) && lstrlenW(exe) < (int)ARRAYSIZE(g_apps[0].exe)) { i = g_nApps++; wcscpy(g_apps[i].exe, exe); }
    if (i >= 0) g_apps[i].on = on;
    LeaveCriticalSection(&g_cs);
    InterlockedIncrement(&g_appsGen);
    if (save && i >= 0 && !is_browser(exe)) {
        DWORD v = on;
        RegSetKeyValueW(HKEY_CURRENT_USER, REG_APPS, exe, REG_DWORD, &v, sizeof v);
    }
}

static void load_apps(void) {
    HKEY k; DWORD i, n, t, v, cb; wchar_t name[260];
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_APPS, 0, KEY_READ, &k)) return;
    for (i = 0; ; i++) {
        n = ARRAYSIZE(name); cb = sizeof v;
        if (RegEnumValueW(k, i, name, &n, NULL, &t, (BYTE *)&v, &cb)) break;
        if (t == REG_DWORD) set_app(name, v != 0, 0);
    }
    RegCloseKey(k);
}

/* "Word、Notion" - returns 0 if nothing is switched on */
static int names_on(wchar_t *out, int cap) {
    int i, n = 0; wchar_t nm[64];
    out[0] = 0;
    EnterCriticalSection(&g_cs);
    for (i = 0; i < g_nApps; i++) if (g_apps[i].on) {
        nice_name(g_apps[i].exe, nm, 64);
        if (lstrlenW(out) + lstrlenW(nm) + 3 >= cap) break;
        if (n++) lstrcatW(out, T(T_SEP));
        lstrcatW(out, nm);
    }
    LeaveCriticalSection(&g_cs);
    return n;
}

/* lower-case exe name of the program that owns the window; "" for ourselves */
static void exe_of(HWND w, wchar_t *out) {
    DWORD pid = 0, n = MAX_PATH; HANDLE p; wchar_t path[MAX_PATH], *b;
    out[0] = 0;
    GetWindowThreadProcessId(w, &pid);
    if (!pid || pid == GetCurrentProcessId()) return;
    p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return;
    if (QueryFullProcessImageNameW(p, 0, path, &n)) {
        b = wcsrchr(path, L'\\'); b = b ? b + 1 : path;
        wcscpy(out, b); CharLowerW(out);
    }
    CloseHandle(p);
}

/* ---------------- what is being composed (shared by the keyboard thread and the panel) ---------------- */

#define PER_PAGE 9
#define PAD_UNITS 300.0                           /* the pad's own coordinates, whatever its size on screen */
#define MAX_STROKES 48
static CRITICAL_SECTION g_st;                     /* guards everything below, and the lookup engine */
static int g_mode = M_READ, g_var = V_NA;
static wchar_t g_comp[40]; static int g_ncomp;    /* letters of the reading, or wedge keys */
static Cand g_cand[ENG_STROKE_MAX]; static int g_ncand, g_sel;
typedef struct { Stroke s; int tap; double x0, y0, x1, y1; int np; POINT pt[160]; } Drawn;
static Drawn g_strk[MAX_STROKES]; static int g_nstrk;

static void refresh_panel(void) { if (g_panel) PostMessageW(g_panel, WM_TP_REFRESH, 0, 0); }

/* call with g_st held */
static void lookup(void) {
    g_sel = 0; g_ncand = 0;
    if (g_mode == M_READ) { if (g_ncomp) g_ncand = eng_reading(g_var, (const u16 *)g_comp, g_cand); }
    else if (g_mode == M_STROKE) {
        char seq[48]; int i;
        for (i = 0; i < g_ncomp; i++) seq[i] = g_comp[i] == L'6' ? '?' : (char)g_comp[i];
        seq[g_ncomp] = 0;
        if (g_ncomp) g_ncand = eng_strokes(g_var, seq, g_cand);
    } else if (g_nstrk) {
        Stroke s[MAX_STROKES]; double x0 = 1e300, y0 = 1e300, x1 = -1e300, y1 = -1e300; int i;
        for (i = 0; i < g_nstrk; i++) {
            s[i] = g_strk[i].s;
            x0 = fmin(x0, g_strk[i].x0); y0 = fmin(y0, g_strk[i].y0);
            x1 = fmax(x1, g_strk[i].x1); y1 = fmax(y1, g_strk[i].y1);
        }
        g_ncand = eng_draw(g_var, s, g_nstrk, x0, y0, x1, y1, g_cand);
    }
}
static void clear_comp(void) { g_ncomp = 0; g_comp[0] = 0; g_ncand = 0; g_sel = 0; g_nstrk = 0; }

static void put(INPUT *in, int *n, WORD vk, WORD scan, DWORD fl) {
    int up;
    for (up = 0; up < 2; up++) {
        INPUT *i = &in[(*n)++];
        ZeroMemory(i, sizeof *i);
        i->type = INPUT_KEYBOARD;
        i->ki.wVk = vk; i->ki.wScan = scan;
        i->ki.dwFlags = fl | (up ? KEYEVENTF_KEYUP : 0);
        i->ki.dwExtraInfo = MAGIC;
    }
}
/* types candidate `i` into the program in front and starts afresh; call with g_st held */
static int commit(int i) {
    INPUT in[2 * 40]; int n = 0; const u16 *c;
    if (i < 0 || i >= g_ncand) return 0;
    for (c = SIGN_CH(g_cand[i].sign); *c && n < 2 * 38; c++) put(in, &n, 0, *c, KEYEVENTF_UNICODE);
    clear_comp();
    SendInput(n, in, sizeof in[0]);
    return 1;
}

/* ---------------- keyboard (runs in its own thread) ---------------- */

static HHOOK g_kb, g_ms;
static HWND g_fgCache; static int g_fgOn; static LONG g_fgGen = -1;
static unsigned char g_swallowed[256];            /* keys we took on the way down: take them on the way up too */

static int held(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

/* Must the keys be left alone? Yes if a Chinese input method is composing, or if the field is a password box. */
static int hands_off(HWND fg) {
    GUITHREADINFO gi = { sizeof gi }; HWND f, ime; DWORD_PTR open = 0, mode = 0; wchar_t cls[64];
    DWORD tid = GetWindowThreadProcessId(fg, NULL);
    f = (GetGUIThreadInfo(tid, &gi) && gi.hwndFocus) ? gi.hwndFocus : fg;
    if (GetClassNameW(f, cls, 64)) {
        CharLowerW(cls);
        if (wcsstr(cls, L"edit") && (GetWindowLongPtrW(f, GWL_STYLE) & ES_PASSWORD)) return 1;
    }
#ifdef TP_TEST_IME      /* Wine has no real IME: test/tedit.c provides a stand-in window */
    for (ime = NULL; (ime = FindWindowExW(NULL, ime, L"FAKEIME", NULL)); ) if (GetWindowThreadProcessId(ime, NULL) == tid) break;
#else
    ime = ImmGetDefaultIMEWnd(f);
#endif
    if (!ime) return 0;
    if (!SendMessageTimeoutW(ime, WM_IME_CONTROL, 0x0005 /*IMC_GETOPENSTATUS*/, 0, SMTO_ABORTIFHUNG, 80, &open)) return 1;
    if (!open) return 0;
    if (!SendMessageTimeoutW(ime, WM_IME_CONTROL, 0x0001 /*IMC_GETCONVERSIONMODE*/, 0, SMTO_ABORTIFHUNG, 80, &mode)) return 1;
    return (mode & IME_CMODE_NATIVE) != 0;
}

/* Keys that mean the same in all three ways of typing, once something is being composed. 1 = taken. */
static int compose_key(DWORD vk, int digitKey, int shift) {
    int page;
    if (shift && digitKey >= 1 && digitKey <= 9) {                /* Shift+3: the third candidate on this page */
        commit(g_sel / PER_PAGE * PER_PAGE + digitKey - 1);
        return 1;
    }
    switch (vk) {
    case VK_RETURN: case VK_SPACE: commit(g_sel); return 1;
    case VK_ESCAPE: clear_comp(); return 1;
    case VK_RIGHT: case VK_TAB: if (g_sel + 1 < g_ncand) g_sel++; return 1;
    case VK_LEFT: if (g_sel > 0) g_sel--; return 1;
    case VK_DOWN: case VK_NEXT: page = g_sel / PER_PAGE + 1; if (page * PER_PAGE < g_ncand) g_sel = page * PER_PAGE; return 1;
    case VK_UP: case VK_PRIOR: page = g_sel / PER_PAGE; if (page > 0) g_sel = (page - 1) * PER_PAGE; return 1;
    }
    return 0;
}

/* 1 = the key is ours and must not reach the program */
static int on_down(const KBDLLHOOKSTRUCT *k) {
    DWORD vk = k->vkCode; HWND fg; HKL hkl; UINT ch; int shift, digitKey = -1, r = 0, composing;
    wchar_t letter = 0, mark = 0;

    switch (vk) {
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: case VK_CAPITAL: case VK_NUMLOCK:
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: case VK_MENU: case VK_LMENU: case VK_RMENU: case VK_LWIN: case VK_RWIN:
        return 0;
    }
    fg = GetForegroundWindow();
    if (fg != g_fgCache || g_fgGen != g_appsGen) {
        wchar_t exe[MAX_PATH];
        g_fgCache = fg; g_fgGen = g_appsGen;
        exe_of(fg, exe); g_fgOn = app_on(exe);
        /* letters typed for another window do not belong here; what was drawn on the pad is cleared when the window in front changes (note_foreground) */
        EnterCriticalSection(&g_st); if (g_mode != M_DRAW) clear_comp(); LeaveCriticalSection(&g_st); refresh_panel();
    }
    if (!g_fgOn) return 0;
    EnterCriticalSection(&g_st);
    composing = g_mode == M_DRAW ? g_nstrk > 0 : g_ncomp > 0;
    if (held(VK_CONTROL) || held(VK_MENU) || held(VK_LWIN) || held(VK_RWIN)) {
        if (composing) { clear_comp(); refresh_panel(); }
        LeaveCriticalSection(&g_st); return 0;
    }
    shift = held(VK_SHIFT);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { digitKey = vk - VK_NUMPAD0; shift = 0; }
    else if (vk != VK_PACKET) {
        hkl = GetKeyboardLayout(GetWindowThreadProcessId(fg, NULL));
        ch = MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, hkl);
        if (ch & 0x80000000) ch = 0;                              /* a dead key */
        ch &= 0xFFFF;
        if (ch >= 'A' && ch <= 'Z') letter = (wchar_t)((shift ^ (GetKeyState(VK_CAPITAL) & 1)) ? ch : ch + 32);
        else if (vk >= '0' && vk <= '9') digitKey = vk - '0';
        else if (!shift && (ch == ',' || ch == '\'' || ch == '`' || ch == '-' || ch == '.')) mark = (wchar_t)ch;
    }

    if (g_mode == M_DRAW) {                                       /* the pad is worked with the mouse; a few keys help */
        if (composing) {
            if (vk == VK_BACK) { g_nstrk--; lookup(); r = 1; }
            else r = compose_key(vk, digitKey, shift);
        }
    } else if (g_mode == M_READ) {
        if (letter || (composing && !shift && digitKey >= 0) || (composing && (mark == ',' || mark == '\'' || mark == '`'))) {
            if (!composing && hands_off(fg)) { LeaveCriticalSection(&g_st); return 0; }
            if (g_ncomp < 32) { g_comp[g_ncomp++] = letter ? letter : mark ? mark : (wchar_t)('0' + digitKey); g_comp[g_ncomp] = 0; lookup(); }
            r = 1;
        } else if (composing) {
            if (vk == VK_BACK) { g_comp[--g_ncomp] = 0; lookup(); r = 1; }
            else if (mark == '-' || mark == '.') { commit(g_sel); r = 1; }     /* sign boundary: enter it and go on */
            else r = compose_key(vk, digitKey, shift);
        }
    } else {
        if (!shift && digitKey >= 1 && digitKey <= 6) {
            if (!composing && hands_off(fg)) { LeaveCriticalSection(&g_st); return 0; }
            if (g_ncomp < 32) { g_comp[g_ncomp++] = (wchar_t)('0' + digitKey); g_comp[g_ncomp] = 0; lookup(); }
            r = 1;
        } else if (composing) {
            if (vk == VK_BACK) { g_comp[--g_ncomp] = 0; lookup(); r = 1; }
            else if (!shift && digitKey >= 0) r = 1;              /* 7 8 9 0 mean nothing here: ignore, do not type them */
            else r = compose_key(vk, digitKey, shift);
        }
    }
    if (!r && composing) clear_comp();                            /* any other key ends the composition and goes through */
    LeaveCriticalSection(&g_st);
    if (r || composing) refresh_panel();
    return r;
}

static int on_key(const KBDLLHOOKSTRUCT *k, int down) {
    DWORD vk = k->vkCode & 0xFF;
    if (!down) { if (g_swallowed[vk]) { g_swallowed[vk] = 0; return 1; } return 0; }
    if (on_down(k)) { g_swallowed[vk] = 1; return 1; }
    g_swallowed[vk] = 0;
    return 0;
}

/* While a new shortcut is being chosen, keys are taken here, before any other program's shortcut
   can react to them. Ctrl, Alt, Shift and the ways out of the window (Alt+Tab, Win...) pass. */
static int pick_key(const KBDLLHOOKSTRUCT *k, int down) {
    UINT vk = k->vkCode, mods;
    if ((vk >= VK_SHIFT && vk <= VK_MENU) || (vk >= VK_LSHIFT && vk <= VK_RMENU) || vk == VK_LWIN || vk == VK_RWIN || vk == VK_CAPITAL || vk == VK_NUMLOCK) return 0;
    mods = (held(VK_CONTROL) ? MOD_CONTROL : 0) | (held(VK_MENU) ? MOD_ALT : 0) | (held(VK_SHIFT) ? MOD_SHIFT : 0);
    if (held(VK_LWIN) || held(VK_RWIN) || vk == VK_TAB || (vk == VK_ESCAPE && mods)) return 0;
    if (down) PostMessageW(g_main, WM_TP_PICK, vk, mods);
    return 1;
}

static LRESULT CALLBACK kb_proc(int code, WPARAM wp, LPARAM lp) {
    const KBDLLHOOKSTRUCT *k = (const KBDLLHOOKSTRUCT *)lp;
    if (code == HC_ACTION && g_cap && k->dwExtraInfo != MAGIC && GetForegroundWindow() == g_main) {
        if (pick_key(k, wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN)) return 1;
        return CallNextHookEx(NULL, code, wp, lp);
    }
    if (code == HC_ACTION && k->dwExtraInfo != MAGIC && on_key(k, wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN)) return 1;
    return CallNextHookEx(NULL, code, wp, lp);
}
/* a click anywhere but on our panel moves the caret: what was being composed no longer belongs there */
static LRESULT CALLBACK ms_proc(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && (wp == WM_LBUTTONDOWN || wp == WM_RBUTTONDOWN || wp == WM_MBUTTONDOWN)) {
        const MSLLHOOKSTRUCT *m = (const MSLLHOOKSTRUCT *)lp; HWND w = WindowFromPoint(m->pt); DWORD pid = 0;
        if (w) GetWindowThreadProcessId(w, &pid);
        if (pid != GetCurrentProcessId()) {
            int had;
            EnterCriticalSection(&g_st); had = g_ncomp > 0; if (g_mode != M_DRAW) clear_comp(); LeaveCriticalSection(&g_st);
            if (had) refresh_panel();
        }
    }
    return CallNextHookEx(NULL, code, wp, lp);
}
static void hook(void) {
    if (g_kb) UnhookWindowsHookEx(g_kb);
    if (g_ms) UnhookWindowsHookEx(g_ms);
    g_kb = SetWindowsHookExW(WH_KEYBOARD_LL, kb_proc, g_inst, 0);
    g_ms = SetWindowsHookExW(WH_MOUSE_LL, ms_proc, g_inst, 0);
    ZeroMemory(g_swallowed, sizeof g_swallowed);
}
static DWORD WINAPI hook_thread(LPVOID ev) {
    MSG m;
    PeekMessageW(&m, NULL, WM_USER, WM_USER, PM_NOREMOVE);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    hook();
    SetEvent((HANDLE)ev);
    while (GetMessageW(&m, NULL, 0, 0) > 0) { if (m.message == WM_TP_REHOOK) hook(); else DispatchMessageW(&m); }
    UnhookWindowsHookEx(g_kb); UnhookWindowsHookEx(g_ms);
    return 0;
}

/* ---------------- the on/off shortcut ---------------- */

static UINT g_hkMods = MOD_CONTROL | MOD_ALT, g_hkVk = 'X';
static int g_hkOk;                                /* registered with Windows */
static int g_hkHeld;                              /* just chosen, keys not yet released */
static int g_capMsg;
static wchar_t g_capText[80], g_capBad[80];

/* Printable name of a key; 0 for keys that make no sense in a shortcut. */
static int key_name(UINT vk, wchar_t *o) {
    static const struct { UINT vk; const wchar_t *n; } K[] = {
        { VK_PAUSE, L"Pause" }, { VK_SCROLL, L"ScrollLock" }, { VK_SPACE, L"Space" }, { VK_HOME, L"Home" }, { VK_END, L"End" },
        { VK_PRIOR, L"PgUp" }, { VK_NEXT, L"PgDn" }, { VK_INSERT, L"Ins" }, { VK_DELETE, L"Del" },
        { VK_LEFT, L"←" }, { VK_UP, L"↑" }, { VK_RIGHT, L"→" }, { VK_DOWN, L"↓" } };
    UINT c; int i;
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) { o[0] = (wchar_t)vk; o[1] = 0; return 1; }
    if (vk >= VK_F1 && vk <= VK_F24) { wsprintfW(o, L"F%d", vk - VK_F1 + 1); return 1; }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { wsprintfW(o, L"Num%d", vk - VK_NUMPAD0); return 1; }
    for (i = 0; i < (int)ARRAYSIZE(K); i++) if (K[i].vk == vk) { wcscpy(o, K[i].n); return 1; }
    c = MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) & 0x7FFF;
    if (vk >= VK_OEM_1 && c > ' ' && c != 0x7F) { o[0] = (wchar_t)c; o[1] = 0; return 1; }
    return 0;
}

static void hk_text(UINT mods, UINT vk, wchar_t *o) {
    wchar_t k[24] = L"";
    o[0] = 0;
    if (mods & MOD_CONTROL) lstrcatW(o, L"Ctrl+");
    if (mods & MOD_ALT)     lstrcatW(o, L"Alt+");
    if (mods & MOD_SHIFT)   lstrcatW(o, L"Shift+");
    if (vk && key_name(vk, k)) lstrcatW(o, k);
}

/* 0 if allowed, else the message that says why not. Ctrl+C, Ctrl+B, Alt+F4 ... must stay
   with the programs that use them, so ordinary keys need two modifiers. */
static int hk_rule(UINT mods, UINT vk) {
    int n = !!(mods & MOD_CONTROL) + !!(mods & MOD_ALT) + !!(mods & MOD_SHIFT);
    if ((vk >= VK_F1 && vk <= VK_F24) || vk == VK_PAUSE || vk == VK_SCROLL) {
        if (vk == VK_F4 && mods == MOD_ALT) return T_NEED2;
        if (vk == VK_F12 && !n) return T_TAKEN;                   /* Windows keeps plain F12 */
        return 0;
    }
    return n >= 2 ? 0 : T_NEED2;
}

static void hk_load(void) {
    DWORD v; wchar_t k[24];
    if (reg_get(L"Hotkey", &v) && key_name(v & 0xFFFF, k) && !hk_rule(v >> 16, v & 0xFFFF)) { g_hkMods = (v >> 16) & 7; g_hkVk = v & 0xFFFF; }
}
static void hk_register(void) { g_hkOk = RegisterHotKey(g_main, 1, g_hkMods | MOD_NOREPEAT, g_hkVk) != 0; }

/* ---------------- drawing helpers, fonts ---------------- */

#define C_INK   RGB(28, 32, 39)
#define C_MUTE  RGB(96, 104, 114)
#define C_ACC   RGB(38, 75, 140)                  /* lapis, as on the web page */
#define C_RED   RGB(176, 70, 44)
#define C_LINE  RGB(222, 226, 230)
#define C_EDGE  RGB(190, 197, 204)
#define C_FIELD RGB(244, 246, 248)
#define C_CLAY  RGB(236, 232, 224)
static const COLORREF C_WEDGE[6] = { 0, RGB(38, 75, 140), RGB(176, 70, 44), RGB(47, 125, 91), RGB(154, 107, 18), RGB(122, 61, 140) };

static const wchar_t *const UI_FACE[NLANG] = { L"Microsoft YaHei UI", L"Microsoft JhengHei UI", L"Segoe UI" };

static HFONT mkfont(int pt10, int weight, const wchar_t *face) {
    return CreateFontW(-MulDiv(pt10, g_dpi, 720), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
}
static void refont(HFONT *f, int pt10, int weight, const wchar_t *face) {
    HFONT old = *f; *f = mkfont(pt10, weight, face);
    if (old) DeleteObject(old);
}
static int text_w(HDC dc, HFONT f, const wchar_t *t) { SIZE z; SelectObject(dc, f); GetTextExtentPoint32W(dc, t, lstrlenW(t), &z); return z.cx; }
static void text(HDC dc, HFONT f, COLORREF c, int x, int y, int w, int h, const wchar_t *t, UINT fl) {
    RECT r = { x, y, x + w, y + h };
    SelectObject(dc, f); SetTextColor(dc, c);
    DrawTextW(dc, t, -1, &r, fl | DT_NOPREFIX);
}
static void fill(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = { x, y, x + w, y + h }; HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b);
}
static void frame(HDC dc, int x, int y, int w, int h, int t, COLORREF c) {
    fill(dc, x, y, w, t, c); fill(dc, x, y + h - t, w, t, c); fill(dc, x, y, t, h, c); fill(dc, x + w - t, y, t, h, c);
}

/* Ṭ š ṣ ṭ ḫ ŋ and the subscript digits are not in the Chinese interface fonts: those letters are drawn in Segoe UI. */
static int is_lat(wchar_t c) { return (c >= 0x00C0 && c <= 0x024F) || (c >= 0x1E00 && c <= 0x1EFF) || (c >= 0x2080 && c <= 0x209F) || (c >= 0x02B0 && c <= 0x02FF); }
/* Width of t[0..n) in font f, special letters in fl; draws it with its baseline at (x, y) if `draw`. */
static int mixed(HDC dc, HFONT f, HFONT fl, int x, int y, const wchar_t *t, int n, int draw) {
    int i = 0, w = 0; SIZE z; UINT al = draw ? SetTextAlign(dc, TA_BASELINE | TA_LEFT) : 0;
    while (i < n) {
        int j = i, lat = is_lat(t[i]);
        while (j < n && is_lat(t[j]) == lat) j++;
        SelectObject(dc, lat ? fl : f);
        if (draw) TextOutW(dc, x + w, y, t + i, j - i);
        GetTextExtentPoint32W(dc, t + i, j - i, &z); w += z.cx; i = j;
    }
    if (draw) SetTextAlign(dc, al);
    return w;
}
/* one line, vertically centred in the box, left-aligned */
static void ui_text(HDC dc, HFONT f, HFONT fl, COLORREF c, int x, int y, int h, const wchar_t *t) {
    TEXTMETRICW tm; SelectObject(dc, f); GetTextMetricsW(dc, &tm); SetTextColor(dc, c);
    mixed(dc, f, fl, x, y + (h - tm.tmHeight) / 2 + tm.tmAscent, t, lstrlenW(t), 1);
}

/* The cuneiform fonts are loaded from the fonts folder for this program only, under names of their own
   ("Tp..."), so that a different version of the same typeface installed in Windows cannot take their place:
   signs are drawn by glyph number, and the numbers belong to these files. The files on disk are not changed. */
static const wchar_t *const FONT_FILE[NVAR] = { L"NotoSansCuneiform-Regular.ttf", L"Santakku.ttf", L"UllikummiA.ttf", L"Assurbanipal.ttf", L"Esagil.ttf" };
static wchar_t g_face[NVAR][LF_FACESIZE];
static int g_fontOk[NVAR];
static wchar_t g_fontDir[MAX_PATH];

static unsigned be16(const BYTE *p) { return p[0] << 8 | p[1]; }
static unsigned be32(const BYTE *p) { return (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static int load_font(int v) {
    wchar_t path[MAX_PATH + 64]; HANDLE f; DWORD size, got = 0, n = 0; BYTE *d; unsigned nt, i, off = 0, len = 0, cnt, so; int named = 0;
    wsprintfW(path, L"%s\\%s", g_fontDir, FONT_FILE[v]);
    f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    size = GetFileSize(f, NULL); d = malloc(size + 16);
    if (!d || !ReadFile(f, d, size, &got, NULL) || got != size || size < 64) { CloseHandle(f); free(d); return 0; }
    CloseHandle(f);
    nt = be16(d + 4);
    for (i = 0; i < nt && 12 + 16 * (i + 1) <= size; i++) if (!memcmp(d + 12 + 16 * i, "name", 4)) { off = be32(d + 12 + 16 * i + 8); len = be32(d + 12 + 16 * i + 12); }
    if (off && off + len <= size && len >= 6) {
        cnt = be16(d + off + 2); so = be16(d + off + 4);
        for (i = 0; i < cnt && 6 + 12 * (i + 1) <= len; i++) {
            const BYTE *r = d + off + 6 + 12 * i; unsigned plat = be16(r), id = be16(r + 6), l = be16(r + 8), o = be16(r + 10); BYTE *s = d + off + so + o;
            if ((id != 1 && id != 4 && id != 16) || so + o + l > len) continue;
            if (plat == 1 && l >= 2) { s[0] = 'T'; s[1] = 'p'; }
            else if ((plat == 3 || plat == 0) && l >= 4) {
                s[0] = 0; s[1] = 'T'; s[2] = 0; s[3] = 'p';
                if (id == 1 && plat == 3 && !named) { unsigned k, m = l / 2 < LF_FACESIZE - 1 ? l / 2 : LF_FACESIZE - 1; for (k = 0; k < m; k++) g_face[v][k] = (wchar_t)be16(s + 2 * k); g_face[v][m] = 0; named = 1; }
            }
        }
    }
    if (named) {                                                  /* the name table changed: put its checksum, and the file's, right again */
        unsigned sum = 0, all = 0, head = 0, j; BYTE *rec = NULL;
        for (i = 0; i < nt; i++) { BYTE *t = d + 12 + 16 * i; if (!memcmp(t, "name", 4)) rec = t; if (!memcmp(t, "head", 4)) head = be32(t + 8); }
        for (j = 0; j + 4 <= ((len + 3) & ~3u) && off + j + 4 <= size; j += 4) sum += be32(d + off + j);
        if (rec) { rec[4] = (BYTE)(sum >> 24); rec[5] = (BYTE)(sum >> 16); rec[6] = (BYTE)(sum >> 8); rec[7] = (BYTE)sum; }
        if (head && head + 12 <= size && !(size & 3)) {
            memset(d + head + 8, 0, 4);
            for (j = 0; j + 4 <= size; j += 4) all += be32(d + j);
            all = 0xB1B0AFBAu - all;
            d[head + 8] = (BYTE)(all >> 24); d[head + 9] = (BYTE)(all >> 16); d[head + 10] = (BYTE)(all >> 8); d[head + 11] = (BYTE)all;
        }
    }
    if (named && AddFontMemResourceEx(d, size, NULL, &n) && n) {
        HDC dc = GetDC(NULL); wchar_t got2[LF_FACESIZE] = L"";
        HFONT h = CreateFontW(-20, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, g_face[v]), old = SelectObject(dc, h);
        GetTextFaceW(dc, LF_FACESIZE, got2); SelectObject(dc, old); DeleteObject(h); ReleaseDC(NULL, dc);
        free(d);
        return !lstrcmpiW(got2, g_face[v]);
    }
    free(d);
    return 0;
}

static struct { int v, em; HFONT f; DWORD used; } g_gf[20];
static DWORD g_gfTick;
static HFONT glyph_font(int v, int em) {
    int i, old = 0;
    for (i = 0; i < (int)ARRAYSIZE(g_gf); i++) {
        if (g_gf[i].f && g_gf[i].v == v && g_gf[i].em == em) { g_gf[i].used = ++g_gfTick; return g_gf[i].f; }
        if (g_gf[i].used < g_gf[old].used) old = i;
    }
    if (g_gf[old].f) DeleteObject(g_gf[old].f);
    g_gf[old].v = v; g_gf[old].em = em; g_gf[old].used = ++g_gfTick;
    return g_gf[old].f = CreateFontW(-em, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, g_face[v]);
}

/* Draws a sign centred in the box, `ink` pixels tall: in the variety's font if that font has the sign,
   otherwise in the reference font and in grey. */
static void draw_sign(HDC dc, int sign, int var, int x, int y, int w, int h, int ink, COLORREF col) {
    int v = var, cid = SIGNS[sign].cid, n, em, base; uint32_t off = g_fontOk[v] ? GLYOFF[v * NCID + cid] : 0; SIZE sz; UINT al; HFONT f;
    if (!off) { v = V_REF; off = g_fontOk[v] ? GLYOFF[cid] : 0; if (var != V_REF) col = C_MUTE; }
    if (!off) {                                                   /* none of ours: let Windows find a font */
        HFONT hf = CreateFontW(-ink, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Historic");
        text(dc, hf, C_MUTE, x, y, w, h, (const wchar_t *)SIGN_CH(sign), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, GetStockObject(SYSTEM_FONT)); DeleteObject(hf);
        return;
    }
    n = GLY[off];
    em = MulDiv(ink, FONT_UPM[v], FONT_YMAX[v] - FONT_YMIN[v]);
    f = glyph_font(v, em); SelectObject(dc, f);
    GetTextExtentPointI(dc, (LPWORD)(GLY + off + 1), n, &sz);
    if (sz.cx > w - S(4) && sz.cx > 0) { em = imax(6, MulDiv(em, w - S(4), sz.cx)); f = glyph_font(v, em); SelectObject(dc, f); GetTextExtentPointI(dc, (LPWORD)(GLY + off + 1), n, &sz); }
    base = y + h / 2 + MulDiv((FONT_YMAX[v] + FONT_YMIN[v]) / 2, em, FONT_UPM[v]);
    al = SetTextAlign(dc, TA_BASELINE | TA_LEFT); SetTextColor(dc, col);
    ExtTextOutW(dc, x + (w - sz.cx) / 2, base, ETO_GLYPH_INDEX, NULL, (LPCWSTR)(GLY + off + 1), n, NULL);
    SetTextAlign(dc, al);
}

static void fonts(void) {
    const wchar_t *ui = UI_FACE[g_lang]; int i;
    refont(&g_fTitle, 165, FW_BOLD, ui);
    refont(&g_fBody,  100, FW_NORMAL, ui);
    refont(&g_fBold,  100, FW_BOLD, ui);
    refont(&g_fSmall,  85, FW_NORMAL, ui);
    refont(&g_fToast, 120, FW_NORMAL, ui);
    refont(&g_fTitleL, 165, FW_BOLD, L"Segoe UI"); refont(&g_fBodyL, 100, FW_NORMAL, L"Segoe UI"); refont(&g_fBoldL, 100, FW_BOLD, L"Segoe UI");
    refont(&g_fKey,   100, FW_NORMAL, L"Segoe UI");               /* transliteration always in Segoe UI: */
    refont(&g_fKeyB,  120, FW_BOLD, L"Segoe UI");                 /* it has š ṣ ṭ ḫ and the subscripts   */
    for (i = 0; i < NLANG; i++) refont(&g_fTab[i], 95, FW_NORMAL, UI_FACE[i]);
    SendMessageW(g_auto, WM_SETFONT, (WPARAM)g_fBody, TRUE); SendMessageW(g_change, WM_SETFONT, (WPARAM)g_fBody, TRUE);
    SendMessageW(g_fontBtn, WM_SETFONT, (WPARAM)g_fBody, TRUE);
    for (i = 0; i < (int)ARRAYSIZE(g_gf); i++) if (g_gf[i].f) { DeleteObject(g_gf[i].f); g_gf[i].f = NULL; g_gf[i].used = 0; }
}

/* ---------------- tray, toast, switch ---------------- */

static void panel_sync(void);
static HWND g_fgSeen;

static void tray(DWORD op, const wchar_t *info) {
    NOTIFYICONDATAW n = { sizeof n }; wchar_t nm[64]; int on = app_on(g_lastApp);
    n.hWnd = g_main; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = WM_TP_TRAY;
    n.hIcon = on ? g_icOn : g_icOff;
    if (g_lastApp[0]) { nice_name(g_lastApp, nm, 64); wsprintfW(n.szTip, T(on ? T_TIP_ON : T_TIP_OFF), nm); }
    else lstrcpynW(n.szTip, T(T_APP), ARRAYSIZE(n.szTip));
    if (info) { n.uFlags |= NIF_INFO; lstrcpynW(n.szInfo, info, ARRAYSIZE(n.szInfo)); lstrcpynW(n.szInfoTitle, T(T_APP), ARRAYSIZE(n.szInfoTitle)); n.dwInfoFlags = NIIF_USER; }
    Shell_NotifyIconW(op, &n);
}

static void toast(const wchar_t *t) {
    HDC dc; SIZE sz; HMONITOR mon; MONITORINFO mi = { sizeof mi }; int w, h;
    lstrcpynW(g_toastText, t, ARRAYSIZE(g_toastText));
    dc = GetDC(g_toast); SelectObject(dc, g_fToast);
    GetTextExtentPoint32W(dc, g_toastText, lstrlenW(g_toastText), &sz); ReleaseDC(g_toast, dc);
    w = sz.cx + S(48); h = sz.cy + S(24);
    mon = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY); GetMonitorInfoW(mon, &mi);
    SetWindowPos(g_toast, HWND_TOPMOST, (mi.rcWork.left + mi.rcWork.right - w) / 2, mi.rcWork.top + S(72), w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetWindowRgn(g_toast, CreateRoundRectRgn(0, 0, w + 1, h + 1, S(12), S(12)), TRUE);
    InvalidateRect(g_toast, NULL, TRUE); UpdateWindow(g_toast);
    SetTimer(g_toast, 1, 1400, NULL);
}

static LRESULT CALLBACK toast_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_TIMER) { KillTimer(w, 1); ShowWindow(w, SW_HIDE); return 0; }
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; RECT r; HDC dc = BeginPaint(w, &ps); HBRUSH b = CreateSolidBrush(RGB(32, 38, 46));
        GetClientRect(w, &r); FillRect(dc, &r, b); DeleteObject(b);
        SelectObject(dc, g_fToast); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
        DrawTextW(dc, g_toastText, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        EndPaint(w, &ps); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static void toggle(const wchar_t *exe) {
    wchar_t nm[64], t[200]; int on;
    if (!exe[0]) { toast(T(T_FIRST)); return; }
    set_app(exe, !app_on(exe), 1);
    on = app_on(exe);
    nice_name(exe, nm, 64);
    wsprintfW(t, T(on ? T_TOAST_ON : T_TOAST_OFF), nm);
    EnterCriticalSection(&g_st); clear_comp(); LeaveCriticalSection(&g_st);
    toast(t); tray(NIM_MODIFY, NULL);
    PostThreadMessageW(g_hookTid, WM_TP_REHOOK, 0, 0);            /* also revives a lost hook */
    InvalidateRect(g_main, NULL, TRUE);
    panel_sync();
}

static void note_foreground(HWND w) {
    wchar_t cls[80] = L"", exe[MAX_PATH];
    if (!w) return;
    GetClassNameW(w, cls, 80);
    if (!wcscmp(cls, L"Shell_TrayWnd") || !wcscmp(cls, L"NotifyIconOverflowWindow") || !wcscmp(cls, L"Shell_SecondaryTrayWnd")
        || !wcscmp(cls, L"TopLevelWindowForOverflowXamlIsland") || !wcscmp(cls, L"#32768")) return;
    exe_of(w, exe);
    if (exe[0] && wcscmp(exe, g_lastApp)) { wcscpy(g_lastApp, exe); tray(NIM_MODIFY, NULL); }
    if (w != g_fgSeen) { g_fgSeen = w; EnterCriticalSection(&g_st); clear_comp(); LeaveCriticalSection(&g_st); }   /* another window: start afresh */
    panel_sync();
}
static void CALLBACK fg_event(HWINEVENTHOOK h, DWORD e, HWND w, LONG o, LONG c, DWORD t, DWORD ms) {
    (void)h; (void)e; (void)o; (void)c; (void)t; (void)ms; note_foreground(w);
}

static int autorun_get(void) { return !RegGetValueW(HKEY_CURRENT_USER, REG_RUN, RUN_NAME, RRF_RT_REG_SZ, NULL, NULL, NULL); }
static void autorun_set(int on) {
    wchar_t p[MAX_PATH], v[MAX_PATH + 16];
    if (on) {
        GetModuleFileNameW(NULL, p, MAX_PATH); wsprintfW(v, L"\"%s\" /tray", p);
        RegSetKeyValueW(HKEY_CURRENT_USER, REG_RUN, RUN_NAME, REG_SZ, v, (lstrlenW(v) + 1) * sizeof(wchar_t));
    } else RegDeleteKeyValueW(HKEY_CURRENT_USER, REG_RUN, RUN_NAME);
    Button_SetCheck(g_auto, autorun_get() ? BST_CHECKED : BST_UNCHECKED);
}

static void tray_menu(void) {
    HMENU m = CreatePopupMenu(); POINT p; wchar_t nm[64], k[80], t[240]; int c;
    if (g_lastApp[0]) {
        nice_name(g_lastApp, nm, 64); wsprintfW(t, T(T_MENU_TOGGLE), nm);
        if (g_hkOk) { hk_text(g_hkMods, g_hkVk, k); lstrcatW(t, L"\t"); lstrcatW(t, k); }
        AppendMenuW(m, MF_STRING | (app_on(g_lastApp) ? MF_CHECKED : 0), IDM_TOGGLE, t);
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    }
    AppendMenuW(m, MF_STRING, IDM_SHOW, T(T_MENU_OPEN));
    AppendMenuW(m, MF_STRING | (autorun_get() ? MF_CHECKED : 0), IDM_AUTORUN, T(T_AUTORUN));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, IDM_EXIT, T(T_MENU_EXIT));
    SetMenuDefaultItem(m, IDM_SHOW, FALSE);
    GetCursorPos(&p); SetForegroundWindow(g_main);
    c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, g_main, NULL);
    PostMessageW(g_main, WM_NULL, 0, 0); DestroyMenu(m);
    if (c) SendMessageW(g_main, WM_COMMAND, c, 0);
}

/* Ends the program. An open menu runs a message loop of its own; close it first, or the main loop
   would never hear of it and the process would stay behind without a window. */
static void finish(void) {
    g_done = 1;
    EndMenu(); SendMessageW(g_main, WM_CANCELMODE, 0, 0);
    PostMessageW(g_main, WM_NULL, 0, 0);
}

/* ---------------- segmented controls: language, way of typing, script ---------------- */

typedef struct { int n, *cur; const wchar_t *(*label)(int); HFONT *(*font)(int); void (*pick)(int); int x[8]; } Seg;
static const wchar_t *lb_lang(int i) { return LANG_TAB[i]; }
static const wchar_t *lb_mode(int i) { return T(T_MODE0 + i); }
static const wchar_t *lb_var(int i)  { return T(T_VAR0 + i); }
static HFONT *ft_lang(int i) { return &g_fTab[i]; }
static HFONT *ft_body(int i) { (void)i; return &g_fBody; }
static void set_lang(int l, int save);
static void set_mode(int m);
static void set_var(int v);
static void pk_lang(int i) { set_lang(i, 1); }
static Seg g_sLang = { NLANG, &g_lang, lb_lang, ft_lang, pk_lang, { 0 } };
static Seg g_sMode = { NMODE, &g_mode, lb_mode, ft_body, set_mode, { 0 } };
static Seg g_sVar  = { NVAR, &g_var, lb_var, ft_body, set_var, { 0 } };

static int seg_measure(Seg *s, HDC dc, int padx) {
    int i, x = 0;
    for (i = 0; i < s->n; i++) { s->x[i] = x; x += text_w(dc, *s->font(i), s->label(i)) + S(padx); }
    s->x[s->n] = x;
    return x;
}
static LRESULT CALLBACK seg_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    Seg *s = (Seg *)GetWindowLongPtrW(w, GWLP_USERDATA); int i;
    if (!s) return DefWindowProcW(w, m, wp, lp);
    switch (m) {
    case WM_PAINT: {
        PAINTSTRUCT ps; RECT r; HDC dc = BeginPaint(w, &ps); int cur = *s->cur;
        GetClientRect(w, &r); SetBkMode(dc, TRANSPARENT);
        fill(dc, 0, 0, r.right, r.bottom, RGB(255, 255, 255));
        for (i = 0; i < s->n; i++) {
            int x = s->x[i], cw = s->x[i + 1] - x, sel = i == cur;
            if (sel) fill(dc, x, 0, cw, r.bottom, C_ACC);
            else if (i && i - 1 != cur) fill(dc, x, 0, 1, r.bottom, C_EDGE);
            text(dc, *s->font(i), sel ? RGB(255, 255, 255) : C_INK, x, 0, cw, r.bottom, s->label(i), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        frame(dc, 0, 0, r.right, r.bottom, 1, C_EDGE);
        fill(dc, s->x[cur], 0, s->x[cur + 1] - s->x[cur], 1, C_ACC);
        fill(dc, s->x[cur], r.bottom - 1, s->x[cur + 1] - s->x[cur], 1, C_ACC);
        if (GetFocus() == w && !(SendMessageW(w, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
            RECT f = { s->x[cur] + S(3), S(3), s->x[cur + 1] - S(3), r.bottom - S(3) };
            SetTextColor(dc, 0); DrawFocusRect(dc, &f);
        }
        EndPaint(w, &ps); return 0; }
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_SETFOCUS: case WM_KILLFOCUS: InvalidateRect(w, NULL, TRUE); return 0;
    case WM_LBUTTONDOWN:
        SetFocus(w);
        for (i = 0; i < s->n; i++) if (GET_X_LPARAM(lp) >= s->x[i] && GET_X_LPARAM(lp) < s->x[i + 1] && i != *s->cur) { s->pick(i); break; }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_RIGHT || wp == VK_DOWN) s->pick((*s->cur + 1) % s->n);
        else if (wp == VK_LEFT || wp == VK_UP) s->pick((*s->cur + s->n - 1) % s->n);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

/* ---------------- the candidate panel ---------------- */

#define PW      596                                /* panel width at 96 dpi */
#define PH_HEAD 34
#define PH_COMP 30
#define PH_CAND 70
#define PH_PAD  188
typedef struct { RECT mode[NMODE], var[NVAR], close, comp, cand[PER_PAGE], prev, next, pad, undo, clear; int w, h, cellW; } PanelPlaces;
static PanelPlaces P;
static int g_drag, g_drawing; static POINT g_dragOff;
static double g_cur[2 * 400]; static int g_ncur;   /* the stroke under the mouse, in pad units */

static const wchar_t *short_var(int i) { return T(T_VARS0 + i); }

static void panel_layout(void) {
    HDC dc = GetDC(g_panel); int i, x, y, w = S(PW), draw;
    EnterCriticalSection(&g_st); draw = g_mode == M_DRAW; LeaveCriticalSection(&g_st);
    x = S(10) + mixed(dc, g_fBold, g_fBoldL, 0, 0, T(T_APP), lstrlenW(T(T_APP)), 0) + S(14);
    for (i = 0; i < NMODE; i++) { int cw = text_w(dc, g_fBody, lb_mode(i)) + S(20); SetRect(&P.mode[i], x, S(5), x + cw, S(PH_HEAD - 5)); x += cw; }
    x += S(12);
    for (i = 0; i < NVAR; i++) { int cw = text_w(dc, g_fBody, short_var(i)) + S(16); SetRect(&P.var[i], x, S(5), x + cw, S(PH_HEAD - 5)); x += cw; }
    if (x + S(44) > w) w = x + S(44);
    SetRect(&P.close, w - S(34), S(3), w - S(4), S(PH_HEAD - 3));
    y = S(PH_HEAD);
    SetRect(&P.comp, S(12), y, w - S(12), y + S(PH_COMP)); y += S(PH_COMP);
    if (draw) {
        int bw = imax(text_w(dc, g_fBody, T(T_UNDO)), text_w(dc, g_fBody, T(T_CLEAR))) + S(28);
        SetRect(&P.pad, S(12), y, S(12) + S(PH_PAD - 8), y + S(PH_PAD - 8));
        SetRect(&P.undo, P.pad.right + S(14), y, P.pad.right + S(14) + bw, y + S(30));
        SetRect(&P.clear, P.undo.right + S(8), y, P.undo.right + S(8) + bw, y + S(30));
        y += S(PH_PAD);
    } else { SetRectEmpty(&P.pad); SetRectEmpty(&P.undo); SetRectEmpty(&P.clear); }
    P.cellW = (w - S(12) - S(12) - S(58)) / PER_PAGE;
    for (i = 0; i < PER_PAGE; i++) SetRect(&P.cand[i], S(12) + i * P.cellW, y, S(12) + (i + 1) * P.cellW, y + S(PH_CAND - 8));
    SetRect(&P.prev, w - S(12) - S(54), y + S(30), w - S(12) - S(28), y + S(PH_CAND - 8));
    SetRect(&P.next, w - S(12) - S(26), y + S(30), w - S(12), y + S(PH_CAND - 8));
    P.w = w; P.h = y + S(PH_CAND);
    ReleaseDC(g_panel, dc);
}

static void panel_place(int first) {
    RECT r; DWORD px, py; int x, y; MONITORINFO mi = { sizeof mi };
    panel_layout();
    GetWindowRect(g_panel, &r);
    if (first) {                                                 /* where it was left; its bottom edge is what stays put */
        GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY), &mi);
        if (reg_get(L"PanelX", &px) && reg_get(L"PanelB", &py)) { x = (int)px; y = (int)py - P.h; }
        else { x = (mi.rcWork.left + mi.rcWork.right - P.w) / 2; y = mi.rcWork.bottom - P.h - S(40); }
    } else { x = r.left; y = r.bottom - P.h; }
    GetMonitorInfoW(MonitorFromPoint((POINT){ x + P.w / 2, y + S(10) }, MONITOR_DEFAULTTONEAREST), &mi);
    x = imax(mi.rcWork.left, imin(x, mi.rcWork.right - P.w)); y = imax(mi.rcWork.top, imin(y, mi.rcWork.bottom - P.h));
    SetWindowPos(g_panel, HWND_TOPMOST, x, y, P.w, P.h, SWP_NOACTIVATE);
    InvalidateRect(g_panel, NULL, FALSE);
}

/* shown while the program in front is switched on */
static void panel_sync(void) {
    int on = app_on(g_lastApp) && GetForegroundWindow() != g_main;
    if (!g_panel) return;
    if (on && !IsWindowVisible(g_panel)) { panel_place(0); ShowWindow(g_panel, SW_SHOWNOACTIVATE); }
    else if (!on && IsWindowVisible(g_panel)) ShowWindow(g_panel, SW_HIDE);
    InvalidateRect(g_panel, NULL, FALSE);
}

static void seg_cell(HDC dc, const RECT *r, const wchar_t *t, int sel, int first) {
    if (sel) fill(dc, r->left, r->top, r->right - r->left, r->bottom - r->top, C_ACC);
    else { fill(dc, r->left, r->top, r->right - r->left, r->bottom - r->top, RGB(255, 255, 255)); if (!first) fill(dc, r->left, r->top, 1, r->bottom - r->top, C_EDGE); }
    text(dc, g_fBody, sel ? RGB(255, 255, 255) : C_INK, r->left, r->top, r->right - r->left, r->bottom - r->top, t, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
}
static void button(HDC dc, const RECT *r, const wchar_t *t, int enabled) {
    fill(dc, r->left, r->top, r->right - r->left, r->bottom - r->top, RGB(255, 255, 255));
    frame(dc, r->left, r->top, r->right - r->left, r->bottom - r->top, 1, C_EDGE);
    text(dc, g_fBody, enabled ? C_INK : C_EDGE, r->left, r->top, r->right - r->left, r->bottom - r->top, t, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
}
static void wedge_chips(HDC dc, int x, int y, int h, const char *keys, int n) {
    int i; wchar_t t[2] = L"?";
    for (i = 0; i < n; i++) {
        int k = keys[i] >= '1' && keys[i] <= '5' ? keys[i] - '0' : 0; HBRUSH b = CreateSolidBrush(k ? C_WEDGE[k] : C_MUTE); HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(NULL_PEN));
        RoundRect(dc, x, y + S(5), x + S(20), y + h - S(4), S(6), S(6));
        SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b);
        t[0] = k ? (wchar_t)keys[i] : L'?';
        text(dc, g_fKey, RGB(255, 255, 255), x, y + S(5), S(20), h - S(9), t, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        x += S(23);
    }
}
static void pad_xy(double ux, double uy, int *x, int *y) {
    int sz = P.pad.right - P.pad.left;
    *x = P.pad.left + (int)(ux * sz / PAD_UNITS + .5); *y = P.pad.top + (int)(uy * sz / PAD_UNITS + .5);
}
static void pad_paint(HDC dc) {
    int i, sz = P.pad.right - P.pad.left, x0, y0, x1, y1; HPEN pen, old;
    fill(dc, P.pad.left, P.pad.top, sz, sz, RGB(255, 255, 255));
    frame(dc, P.pad.left, P.pad.top, sz, sz, 1, C_EDGE);
    pen = CreatePen(PS_DOT, 1, C_LINE); old = SelectObject(dc, pen);
    MoveToEx(dc, P.pad.left + sz / 2, P.pad.top + S(6), NULL); LineTo(dc, P.pad.left + sz / 2, P.pad.bottom - S(6));
    MoveToEx(dc, P.pad.left + S(6), P.pad.top + sz / 2, NULL); LineTo(dc, P.pad.right - S(6), P.pad.top + sz / 2);
    SelectObject(dc, old); DeleteObject(pen);
    for (i = 0; i < g_nstrk; i++) {                               /* each stroke redrawn as the wedge it was read as */
        const Drawn *d = &g_strk[i]; int k = d->s.t - '0'; COLORREF c = C_WEDGE[k >= 1 && k <= 5 ? k : 1]; HBRUSH b; HGDIOBJ ob;
        pen = CreatePen(PS_SOLID, S(3), c); old = SelectObject(dc, pen);
        if (d->s.t == '5') {
            if (d->tap || d->np < 3) { pad_xy(d->s.hx, d->s.hy, &x0, &y0); MoveToEx(dc, x0 + S(7), y0 - S(7), NULL); LineTo(dc, x0 - S(5), y0); LineTo(dc, x0 + S(7), y0 + S(7)); }
            else Polyline(dc, d->pt, d->np);
        } else {
            double ux, uy, L; POINT tri[3]; int kk = S(6);
            pad_xy(d->s.hx, d->s.hy, &x0, &y0); pad_xy(d->s.ox, d->s.oy, &x1, &y1);
            MoveToEx(dc, x0, y0, NULL); LineTo(dc, x1, y1);
            L = sqrt((double)(x1 - x0) * (x1 - x0) + (double)(y1 - y0) * (y1 - y0)); if (L < 1) L = 1;
            ux = (x1 - x0) / L; uy = (y1 - y0) / L;
            tri[0].x = (LONG)(x0 - uy * kk); tri[0].y = (LONG)(y0 + ux * kk); tri[1].x = (LONG)(x0 + uy * kk); tri[1].y = (LONG)(y0 - ux * kk);
            tri[2].x = (LONG)(x0 + ux * kk * 1.6); tri[2].y = (LONG)(y0 + uy * kk * 1.6);
            b = CreateSolidBrush(c); ob = SelectObject(dc, b); Polygon(dc, tri, 3); SelectObject(dc, ob); DeleteObject(b);
        }
        SelectObject(dc, old); DeleteObject(pen);
    }
    if (g_ncur > 1) {
        pen = CreatePen(PS_SOLID, S(3), C_INK); old = SelectObject(dc, pen);
        pad_xy(g_cur[0], g_cur[1], &x0, &y0); MoveToEx(dc, x0, y0, NULL);
        for (i = 1; i < g_ncur; i++) { pad_xy(g_cur[2 * i], g_cur[2 * i + 1], &x0, &y0); LineTo(dc, x0, y0); }
        SelectObject(dc, old); DeleteObject(pen);
    }
}

static void panel_paint(HDC dc) {
    int i, page, pages, n; wchar_t t[80]; char keys[64];
    fill(dc, 0, 0, P.w, P.h, RGB(255, 255, 255));
    fill(dc, 0, 0, P.w, S(PH_HEAD), C_FIELD); fill(dc, 0, S(PH_HEAD) - 1, P.w, 1, C_LINE);
    SetBkMode(dc, TRANSPARENT);
    ui_text(dc, g_fBold, g_fBoldL, C_ACC, S(10), 0, S(PH_HEAD), T(T_APP));
    EnterCriticalSection(&g_st);
    for (i = 0; i < NMODE; i++) seg_cell(dc, &P.mode[i], lb_mode(i), i == g_mode, i == 0);
    frame(dc, P.mode[0].left, P.mode[0].top, P.mode[NMODE - 1].right - P.mode[0].left, P.mode[0].bottom - P.mode[0].top, 1, C_EDGE);
    for (i = 0; i < NVAR; i++) seg_cell(dc, &P.var[i], short_var(i), i == g_var, i == 0);
    frame(dc, P.var[0].left, P.var[0].top, P.var[NVAR - 1].right - P.var[0].left, P.var[0].bottom - P.var[0].top, 1, C_EDGE);
    text(dc, g_fTitle, C_MUTE, P.close.left, P.close.top - S(2), P.close.right - P.close.left, P.close.bottom - P.close.top, L"×", DT_SINGLELINE | DT_VCENTER | DT_CENTER);

    /* what has been typed so far */
    if (g_mode == M_READ) {
        if (g_ncomp) { eng_pretty((const u16 *)g_comp, (u16 *)t, 80); text(dc, g_fKeyB, C_INK, P.comp.left, P.comp.top, P.comp.right - P.comp.left, S(PH_COMP), t, DT_SINGLELINE | DT_VCENTER); }
        else text(dc, g_fBody, C_MUTE, P.comp.left, P.comp.top, P.comp.right - P.comp.left, S(PH_COMP), T(T_HINT0), DT_SINGLELINE | DT_VCENTER);
    } else {
        n = 0;
        if (g_mode == M_STROKE) for (i = 0; i < g_ncomp && n < 60; i++) keys[n++] = g_comp[i] == L'6' ? '?' : (char)g_comp[i];
        else for (i = 0; i < g_nstrk && n < 60; i++) keys[n++] = g_strk[i].s.t;
        if (n) { wedge_chips(dc, P.comp.left, P.comp.top, S(PH_COMP), keys, imin(n, 22)); wsprintfW(t, L"%d", n); text(dc, g_fBody, C_MUTE, P.comp.right - S(40), P.comp.top, S(40), S(PH_COMP), t, DT_SINGLELINE | DT_VCENTER | DT_RIGHT); }
        else text(dc, g_fBody, C_MUTE, P.comp.left, P.comp.top, P.comp.right - P.comp.left, S(PH_COMP), T(g_mode == M_STROKE ? T_HINT1 : T_HINT2), DT_SINGLELINE | DT_VCENTER);
    }
    if (g_mode == M_DRAW) {
        pad_paint(dc);
        button(dc, &P.undo, T(T_UNDO), g_nstrk > 0); button(dc, &P.clear, T(T_CLEAR), g_nstrk > 0);
        { RECT r = { P.undo.left, P.undo.bottom + S(10), P.w - S(14), P.pad.bottom }; SelectObject(dc, g_fSmall); SetTextColor(dc, C_MUTE); DrawTextW(dc, T(T_HELP2), -1, &r, DT_WORDBREAK | DT_NOPREFIX | DT_END_ELLIPSIS | DT_EDITCONTROL); }
    }

    /* candidates */
    page = g_sel / PER_PAGE; pages = (g_ncand + PER_PAGE - 1) / PER_PAGE;
    fill(dc, 0, P.cand[0].top - S(4), P.w, 1, C_LINE);
    if (!g_ncand && (g_ncomp || g_nstrk))
        text(dc, g_fBody, C_MUTE, P.cand[0].left, P.cand[0].top, P.w - S(24), P.cand[0].bottom - P.cand[0].top, T(T_NOSIGN), DT_SINGLELINE | DT_VCENTER);
    for (i = 0; i < PER_PAGE && page * PER_PAGE + i < g_ncand; i++) {
        const Cand *c = &g_cand[page * PER_PAGE + i]; const RECT *r = &P.cand[i]; int sel = page * PER_PAGE + i == g_sel, w = r->right - r->left, h = r->bottom - r->top;
        if (sel) { fill(dc, r->left + 1, r->top, w - 2, h, C_CLAY); frame(dc, r->left + 1, r->top, w - 2, h, 1, C_ACC); }
        wsprintfW(t, L"%d", i + 1); text(dc, g_fSmall, C_MUTE, r->left + S(5), r->top + S(1), S(14), S(14), t, DT_SINGLELINE);
        draw_sign(dc, c->sign, g_var, r->left + S(2), r->top + S(2), w - S(4), h - S(20), S(30), C_INK);
        text(dc, g_fKey, sel ? C_ACC : C_MUTE, r->left + S(2), r->bottom - S(19), w - S(4), S(18), (const wchar_t *)c->reading, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
    }
    if (pages > 1) {
        wsprintfW(t, L"%d/%d", page + 1, pages); text(dc, g_fSmall, C_MUTE, P.prev.left, P.prev.top - S(22), P.next.right - P.prev.left, S(18), t, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        text(dc, g_fBold, page > 0 ? C_INK : C_EDGE, P.prev.left, P.prev.top, P.prev.right - P.prev.left, P.prev.bottom - P.prev.top, L"‹", DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        text(dc, g_fBold, page + 1 < pages ? C_INK : C_EDGE, P.next.left, P.next.top, P.next.right - P.next.left, P.next.bottom - P.next.top, L"›", DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    }
    LeaveCriticalSection(&g_st);
    frame(dc, 0, 0, P.w, P.h, 1, C_EDGE);
}

static int in(const RECT *r, int x, int y) { return x >= r->left && x < r->right && y >= r->top && y < r->bottom; }

static void pad_point(int x, int y) {
    int sz = P.pad.right - P.pad.left; double ux = (x - P.pad.left) * PAD_UNITS / sz, uy = (y - P.pad.top) * PAD_UNITS / sz;
    ux = fmax(0, fmin(PAD_UNITS, ux)); uy = fmax(0, fmin(PAD_UNITS, uy));
    if (g_ncur && fabs(ux - g_cur[2 * g_ncur - 2]) + fabs(uy - g_cur[2 * g_ncur - 1]) < 1.5) return;
    if (g_ncur < 400) { g_cur[2 * g_ncur] = ux; g_cur[2 * g_ncur + 1] = uy; g_ncur++; }
}
static void pad_finish(void) {
    int i, tap = 0;
    if (g_ncur < 1) return;
    EnterCriticalSection(&g_st);
    if (g_nstrk < MAX_STROKES) {
        Drawn *d = &g_strk[g_nstrk]; int step = g_ncur > 160 ? (g_ncur + 159) / 160 : 1;
        d->s = eng_classify(g_cur, g_ncur, &tap); d->tap = tap; d->x0 = d->y0 = 1e300; d->x1 = d->y1 = -1e300; d->np = 0;
        for (i = 0; i < g_ncur; i++) {
            double x = g_cur[2 * i], y = g_cur[2 * i + 1]; int px, py;
            d->x0 = fmin(d->x0, x); d->y0 = fmin(d->y0, y); d->x1 = fmax(d->x1, x); d->y1 = fmax(d->y1, y);
            if (i % step == 0 && d->np < 160) { pad_xy(x, y, &px, &py); d->pt[d->np].x = px; d->pt[d->np].y = py; d->np++; }
        }
        g_nstrk++; lookup();
    }
    LeaveCriticalSection(&g_st);
    g_ncur = 0;
}

static LRESULT CALLBACK panel_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp), i;
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;                  /* the program being typed into keeps the keyboard */
    case WM_TP_REFRESH: InvalidateRect(w, NULL, FALSE); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps), mem = CreateCompatibleDC(dc); HBITMAP bmp = CreateCompatibleBitmap(dc, P.w, P.h), old = SelectObject(mem, bmp);
        panel_paint(mem); BitBlt(dc, 0, 0, P.w, P.h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem); EndPaint(w, &ps); return 0; }
    case WM_LBUTTONDOWN: {
        int mode, hit = 0;
        EnterCriticalSection(&g_st); mode = g_mode; LeaveCriticalSection(&g_st);
        for (i = 0; i < NMODE; i++) if (in(&P.mode[i], x, y)) { set_mode(i); return 0; }
        for (i = 0; i < NVAR; i++) if (in(&P.var[i], x, y)) { set_var(i); return 0; }
        if (in(&P.close, x, y)) { if (g_lastApp[0] && app_on(g_lastApp)) toggle(g_lastApp); return 0; }
        if (mode == M_DRAW && in(&P.pad, x, y)) { SetCapture(w); g_drawing = 1; g_ncur = 0; pad_point(x, y); InvalidateRect(w, NULL, FALSE); return 0; }
        EnterCriticalSection(&g_st);
        if (mode == M_DRAW && in(&P.undo, x, y)) { if (g_nstrk) { g_nstrk--; lookup(); } hit = 1; }
        else if (mode == M_DRAW && in(&P.clear, x, y)) { clear_comp(); hit = 1; }
        else if (in(&P.prev, x, y)) { int p = g_sel / PER_PAGE; if (p > 0) g_sel = (p - 1) * PER_PAGE; hit = 1; }
        else if (in(&P.next, x, y)) { int p = g_sel / PER_PAGE + 1; if (p * PER_PAGE < g_ncand) g_sel = p * PER_PAGE; hit = 1; }
        else for (i = 0; i < PER_PAGE; i++) if (in(&P.cand[i], x, y)) { if (commit(g_sel / PER_PAGE * PER_PAGE + i)) hit = 1; break; }
        LeaveCriticalSection(&g_st);
        if (hit) { InvalidateRect(w, NULL, FALSE); return 0; }
        if (y < S(PH_HEAD)) { POINT p; RECT r; GetCursorPos(&p); GetWindowRect(w, &r); g_dragOff.x = p.x - r.left; g_dragOff.y = p.y - r.top; g_drag = 1; SetCapture(w); }
        return 0; }
    case WM_MOUSEMOVE:
        if (g_drawing) { pad_point(x, y); InvalidateRect(w, &P.pad, FALSE); }
        else if (g_drag) { POINT p; GetCursorPos(&p); SetWindowPos(w, NULL, p.x - g_dragOff.x, p.y - g_dragOff.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); }
        return 0;
    case WM_LBUTTONUP:
        if (g_drawing) { g_drawing = 0; ReleaseCapture(); pad_point(x, y); pad_finish(); InvalidateRect(w, NULL, FALSE); }
        else if (g_drag) { RECT r; g_drag = 0; ReleaseCapture(); GetWindowRect(w, &r); reg_set(L"PanelX", (DWORD)r.left); reg_set(L"PanelB", (DWORD)r.bottom); }
        return 0;
    case WM_CAPTURECHANGED: g_drag = 0; if (g_drawing) { g_drawing = 0; g_ncur = 0; InvalidateRect(w, NULL, FALSE); } return 0;
    case WM_DPICHANGED: g_dpi = HIWORD(wp); fonts(); panel_place(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static void layout(void);
static void set_mode(int m) {
    if (m < 0 || m >= NMODE) return;
    EnterCriticalSection(&g_st); g_mode = m; clear_comp(); LeaveCriticalSection(&g_st);
    reg_set(L"Mode", m);
    if (g_panel) panel_place(0);
    InvalidateRect(g_segMode, NULL, TRUE); if (g_main) layout();
}
static void set_var(int v) {
    if (v < 0 || v >= NVAR) return;
    EnterCriticalSection(&g_st); g_var = v; lookup(); LeaveCriticalSection(&g_st);
    reg_set(L"Var", v);
    if (g_panel) InvalidateRect(g_panel, NULL, FALSE);
    InvalidateRect(g_segVar, NULL, TRUE);
}

/* ---------------- main window ---------------- */

#define PAD   24
#define HKY   68                                   /* shortcut row */
#define HKH   30
#define FOOT  (12 + 32 + 20)                       /* gap, buttons, margin */
typedef struct { int boxX, boxW, paraY, paraH, onY, d1, modeY, varY, lblW, helpY, helpH, d2, noteY, noteH; } Places;
static Places L;

/* Own line breaking, so that Chinese wraps the same way on every Windows: at spaces, and between
   Chinese characters unless that would start a line with a closing mark or end it with an opening one. */
static int can_break(wchar_t a, wchar_t b) {
    if (a == L' ' || b == L' ') return 1;
    if (wcschr(L"，。、；：？！）」』”’…,.;:?!)", b) || wcschr(L"（「『“‘(", a)) return 0;
    return a >= 0x2E80 || b >= 0x2E80;
}
/* Draws (or only measures) a paragraph `w` wide; returns its height. */
static int para(HDC dc, HFONT f, HFONT fl, int x, int y, int w, const wchar_t *t, int draw) {
    TEXTMETRICW tm; int n = lstrlenW(t), i = 0, top = y, j, k;
    SelectObject(dc, f); GetTextMetricsW(dc, &tm);
    while (i < n) {
        for (k = i + 1; k < n && mixed(dc, f, fl, 0, 0, t + i, k + 1 - i, 0) <= w; k++) ;
        if (k < n) {
            for (j = k; j > i + 1 && !can_break(t[j - 1], t[j]); j--) ;
            if (j > i + 1) k = j;
        }
        if (draw) mixed(dc, f, fl, x, y + tm.tmAscent, t + i, k - i, 1);
        y += tm.tmHeight + S(2);
        for (i = k; i < n && t[i] == L' '; i++) ;
    }
    return y - top;
}

/* Positions for a client area `cw` wide; returns the smallest sensible client height. */
static int measure(int cw) {
    static const int Pm[] = { T_PARA, T_HELP, T_NEED2, T_LOST };
    HDC dc = GetDC(g_main); wchar_t k[80], t[700]; int i, w = cw - 2 * S(PAD);
    seg_measure(&g_sLang, dc, 26); seg_measure(&g_sMode, dc, 30); seg_measure(&g_sVar, dc, 22);
    hk_text(g_hkMods, g_hkVk, k);
    L.boxX = S(PAD) + text_w(dc, g_fBold, T(T_HK_LABEL)) + S(14);
    L.boxW = imax(imax(S(140), text_w(dc, g_fBody, T(T_PRESS)) + S(28)), text_w(dc, g_fKeyB, k) + S(28));
    L.paraY = S(HKY + HKH + 10);
    for (i = 0, L.paraH = 0; i < (int)ARRAYSIZE(Pm); i++) {       /* room for the longest, so nothing jumps */
        wsprintfW(t, T(Pm[i]), k);
        L.paraH = imax(L.paraH, para(dc, g_fBody, g_fBodyL, 0, 0, w, t, 0));
    }
    L.onY = L.paraY + L.paraH + S(6);
    L.d1 = L.onY + S(22 + 12);
    L.lblW = imax(text_w(dc, g_fBold, T(T_MODE_LABEL)), text_w(dc, g_fBold, T(T_VAR_LABEL))) + S(14);
    L.modeY = L.d1 + S(14);
    L.varY = L.modeY + S(30 + 10);
    L.helpY = L.varY + S(30 + 12);
    for (i = 0, L.helpH = 0; i < NMODE; i++) L.helpH = imax(L.helpH, para(dc, g_fBody, g_fBodyL, 0, 0, w, T(T_HELP0 + i), 0));
    L.d2 = L.helpY + L.helpH + S(10);
    L.noteY = L.d2 + S(12);
    L.noteH = para(dc, g_fBody, g_fBodyL, 0, 0, w, T(T_FONTNOTE), 0);
    ReleaseDC(g_main, dc);
    return L.noteY + L.noteH + S(FOOT);
}

static void layout(void) {
    RECT r; int bw, fw; HDC dc;
    GetClientRect(g_main, &r);
    if (r.right < S(300)) return;
    measure(r.right);
    dc = GetDC(g_main);
    bw = imax(text_w(dc, g_fBody, T(T_CHANGE)), text_w(dc, g_fBody, T(T_CANCEL))) + S(32);
    fw = text_w(dc, g_fBody, T(T_FONTDIR)) + S(36);
    ReleaseDC(g_main, dc);
    MoveWindow(g_seg, r.right - S(PAD) - g_sLang.x[NLANG], S(21), g_sLang.x[NLANG], S(28), TRUE);
    MoveWindow(g_change, L.boxX + L.boxW + S(8), S(HKY), bw, S(HKH), TRUE);
    MoveWindow(g_segMode, S(PAD) + L.lblW, L.modeY, g_sMode.x[NMODE], S(30), TRUE);
    MoveWindow(g_segVar, S(PAD) + L.lblW, L.varY, g_sVar.x[NVAR], S(30), TRUE);
    MoveWindow(g_fontBtn, r.right - S(PAD) - fw, r.bottom - S(20 + 32), fw, S(32), TRUE);
    MoveWindow(g_auto, S(PAD), r.bottom - S(20 + 28), S(260), S(24), TRUE);
    InvalidateRect(g_main, NULL, TRUE); InvalidateRect(g_seg, NULL, TRUE); InvalidateRect(g_segMode, NULL, TRUE); InvalidateRect(g_segVar, NULL, TRUE);
}

static void paint(HDC dc, RECT cr) {
    const UINT ONE = DT_SINGLELINE | DT_VCENTER;
    int any, W = cr.right - 2 * S(PAD), x, mode; wchar_t k[80], t[700], names[600];
    SetBkMode(dc, TRANSPARENT);
    ui_text(dc, g_fTitle, g_fTitleL, C_INK, S(PAD), S(16), S(38), T(T_TITLE));

    /* shortcut */
    text(dc, g_fBold, C_INK, S(PAD), S(HKY), L.boxX, S(HKH), T(T_HK_LABEL), ONE);
    fill(dc, L.boxX, S(HKY), L.boxW, S(HKH), g_cap ? RGB(255, 255, 255) : C_FIELD);
    frame(dc, L.boxX, S(HKY), L.boxW, S(HKH), g_cap ? S(2) : imax(1, S(1)), g_cap ? C_ACC : g_hkOk ? C_EDGE : C_RED);
    hk_text(g_hkMods, g_hkVk, k);
    if (g_cap && !g_capText[0]) text(dc, g_fBody, C_MUTE, L.boxX, S(HKY), L.boxW, S(HKH), T(T_PRESS), ONE | DT_CENTER);
    else text(dc, g_fKeyB, g_cap || g_hkOk ? C_INK : C_RED, L.boxX, S(HKY), L.boxW, S(HKH), g_cap ? g_capText : k, ONE | DT_CENTER);

    if (g_cap) wsprintfW(t, T(g_capMsg), g_capBad); else wsprintfW(t, T(g_hkOk ? T_PARA : T_LOST), k);
    SetTextColor(dc, (g_cap ? g_capMsg != T_HELP : !g_hkOk) ? C_RED : C_MUTE);
    para(dc, g_fBody, g_fBodyL, S(PAD), L.paraY, W, t, 1);

    any = names_on(names, ARRAYSIZE(names));
    text(dc, g_fBold, C_INK, S(PAD), L.onY, W, S(22), T(T_ONNOW), ONE);
    x = text_w(dc, g_fBold, T(T_ONNOW)) + (g_lang == ENG ? S(2) : 0);
    text(dc, any ? g_fBold : g_fBody, any ? C_ACC : C_MUTE, S(PAD) + x, L.onY, W - x, S(22), any ? names : T(T_NONE), ONE | DT_END_ELLIPSIS);

    /* how to type */
    fill(dc, S(PAD), L.d1, W, 1, C_LINE);
    text(dc, g_fBold, C_INK, S(PAD), L.modeY, L.lblW, S(30), T(T_MODE_LABEL), ONE);
    text(dc, g_fBold, C_INK, S(PAD), L.varY, L.lblW, S(30), T(T_VAR_LABEL), ONE);
    EnterCriticalSection(&g_st); mode = g_mode; LeaveCriticalSection(&g_st);
    SetTextColor(dc, C_INK);
    para(dc, g_fBody, g_fBodyL, S(PAD), L.helpY, W, T(T_HELP0 + mode), 1);

    fill(dc, S(PAD), L.d2, W, 1, C_LINE);
    SetTextColor(dc, C_MUTE);
    para(dc, g_fBody, g_fBodyL, S(PAD), L.noteY, W, T(T_FONTNOTE), 1);
}

/* Waiting for a new shortcut. The old one is let go first, so that it can be pressed too. */
static void cap_begin(void) {
    if (g_hkOk) UnregisterHotKey(g_main, 1);
    g_hkOk = 0; g_cap = 1; g_capMsg = T_HELP; g_capText[0] = g_capBad[0] = 0;
    SetWindowTextW(g_change, T(T_CANCEL));
    SetFocus(g_main);
    InvalidateRect(g_main, NULL, TRUE);
}
static void cap_end(int refocus) {
    g_cap = 0;
    if (!g_hkOk) hk_register();
    SetWindowTextW(g_change, T(T_CHANGE));
    if (refocus) SetFocus(g_change);
    layout();
}
static UINT mods_now(void) {
    return (GetKeyState(VK_CONTROL) < 0 ? MOD_CONTROL : 0) | (GetKeyState(VK_MENU) < 0 ? MOD_ALT : 0) | (GetKeyState(VK_SHIFT) < 0 ? MOD_SHIFT : 0);
}
/* The user pressed a complete combination. */
static void cap_pick(UINT vk, UINT mods) {
    wchar_t k[24], t[200]; int rule;
    if (!g_cap) return;
    if (vk == VK_ESCAPE && !mods) { cap_end(1); return; }
    if (!key_name(vk, k)) return;
    hk_text(mods, vk, g_capText); wcscpy(g_capBad, g_capText);
    rule = hk_rule(mods, vk);
    if (!rule) {
        if (RegisterHotKey(g_main, 1, mods | MOD_NOREPEAT, vk)) {
            g_hkOk = g_hkHeld = 1; g_hkMods = mods; g_hkVk = vk;
            reg_set(L"Hotkey", mods << 16 | vk);
            wsprintfW(t, T(T_CHANGED), g_capText);
            cap_end(1); toast(t);
            return;
        }
        rule = T_TAKEN;
    }
    g_capMsg = rule;
    InvalidateRect(g_main, NULL, TRUE);
}
/* Keyboard messages while choosing: shows Ctrl/Alt/Shift as they go down. Ordinary keys normally
   come through pick_key; this is the second way in, should the keyboard hook be missing. */
static int cap_key(const MSG *m) {
    UINT vk, mods; int up = m->message == WM_KEYUP || m->message == WM_SYSKEYUP;
    if (up) g_hkHeld = 0;
    if (!g_cap || m->message < WM_KEYFIRST || m->message > WM_KEYLAST) return 0;
    if (!up && m->message != WM_KEYDOWN && m->message != WM_SYSKEYDOWN) return 1;
    vk = (UINT)m->wParam; mods = mods_now();
    if (vk == VK_PROCESSKEY) vk = ImmGetVirtualKey(m->hwnd);
    if (up || vk == VK_CONTROL || vk == VK_MENU || vk == VK_SHIFT) { hk_text(mods, 0, g_capText); InvalidateRect(g_main, NULL, TRUE); }
    else if (!(m->lParam & 0x40000000) && GetKeyState(VK_LWIN) >= 0 && GetKeyState(VK_RWIN) >= 0) cap_pick(vk, mods);
    return 1;
}

static void set_lang(int l, int save) {
    if (l < 0 || l >= NLANG) return;
    if (g_cap) cap_end(0);
    g_lang = l;
    if (save) reg_set(L"Lang", l);
    SetWindowTextW(g_main, T(T_TITLE)); SetWindowTextW(g_change, T(T_CHANGE));
    SetWindowTextW(g_fontBtn, T(T_FONTDIR)); SetWindowTextW(g_auto, T(T_AUTORUN));
    SetWindowTextW(g_seg, LANG_TAB[l]);
    fonts(); layout();
    if (IsWindowVisible(g_main) && !IsIconic(g_main) && !IsZoomed(g_main)) {   /* more room if the wording needs it */
        RECT w, c, wa; int more;
        GetWindowRect(g_main, &w); GetClientRect(g_main, &c); SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        more = measure(c.right) - c.bottom;
        if (more > 0) {
            int h = min(w.bottom - w.top + more, wa.bottom - wa.top);
            SetWindowPos(g_main, NULL, w.left, max(wa.top, min(w.top, wa.bottom - h)), w.right - w.left, h, SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
    if (g_panel) panel_place(0);
    tray(NIM_MODIFY, NULL);
}
static int first_lang(void) {
    DWORD v; LANGID u = GetUserDefaultUILanguage(); int sub = SUBLANGID(u);
    if (reg_get(L"Lang", &v) && v < NLANG) return (int)v;
    if (PRIMARYLANGID(u) != LANG_CHINESE) return ENG;
    return sub == SUBLANG_NEUTRAL || sub == SUBLANG_CHINESE_SIMPLIFIED || sub == SUBLANG_CHINESE_SINGAPORE ? ZHS : ZHT;
}

static void show_main(void) {
    ShowWindow(g_main, IsIconic(g_main) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(g_main);
}

static LRESULT CALLBACK main_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (g_taskbarMsg && m == g_taskbarMsg) { tray(NIM_ADD, NULL); return 0; }
    switch (m) {
    case WM_SIZE: if (g_fBody && wp != SIZE_MINIMIZED) layout(); return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *i = (MINMAXINFO *)lp; RECT r = { 0, 0, S(600), 0 }, wa; Places keep = L;
        if (!g_fBody) return 0;
        r.bottom = measure(r.right); L = keep;
        AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0);
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);        /* never taller than the screen */
        i->ptMinTrackSize.x = r.right - r.left;
        i->ptMinTrackSize.y = min(r.bottom - r.top, wa.bottom - wa.top);
        return 0; }
    case WM_DPICHANGED: {
        RECT *r = (RECT *)lp; g_dpi = HIWORD(wp); fonts();
        SetWindowPos(w, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); layout(); return 0; }
    case WM_PAINT: { PAINTSTRUCT ps; RECT r; HDC dc = BeginPaint(w, &ps); GetClientRect(w, &r); paint(dc, r); EndPaint(w, &ps); return 0; }
    case WM_CTLCOLORSTATIC: SetBkColor((HDC)wp, RGB(255, 255, 255)); return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            HWND f = GetFocus();
            if (g_cap) cap_end(0);
            g_hkHeld = 0;
            if (f && IsChild(w, f)) g_lastFocus = f;
        }
        panel_sync();
        break;
    case WM_SETFOCUS: if (!g_cap) SetFocus(g_lastFocus ? g_lastFocus : g_segMode); return 0;
    case WM_HOTKEY: {
        wchar_t e[MAX_PATH]; HWND f = GetForegroundWindow();
        if (g_hkHeld) return 0;
        if ((g_hkMods & MOD_ALT) && !(g_hkMods & MOD_CONTROL)) {  /* keep a lone Alt from opening the program's menu */
            INPUT in[2]; int n = 0; put(in, &n, 0xE8, 0, 0); SendInput(n, in, sizeof in[0]);
        }
        note_foreground(f); exe_of(f, e); toggle(e); return 0; }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_CHANGE: if (g_cap) cap_end(1); else cap_begin(); return 0;
        case ID_FONTDIR: ShellExecuteW(w, L"open", g_fontDir, NULL, NULL, SW_SHOWNORMAL); return 0;
        case ID_AUTORUN: case IDM_AUTORUN: autorun_set(!autorun_get()); return 0;
        case IDM_TOGGLE: toggle(g_lastApp); return 0;
        case IDM_SHOW: show_main(); return 0;
        case IDM_EXIT: finish(); return 0;
        }
        break;
    case WM_TP_TRAY:
        if (lp == WM_LBUTTONUP || lp == NIN_BALLOONUSERCLICK) show_main();
        else if (lp == WM_RBUTTONUP) tray_menu();
        return 0;
    case WM_TP_SHOW: if (g_done) return 0; show_main(); return 1;
    case WM_TP_PICK: cap_pick((UINT)wp, (UINT)lp); return 0;
    case WM_TP_QUIT: finish(); return 0;
    case WM_TP_SET: if (wp == 0) set_mode((int)lp); else if (wp == 1) set_var((int)lp); return 0;
    case WM_POWERBROADCAST: if (wp == PBT_APMRESUMEAUTOMATIC) PostThreadMessageW(g_hookTid, WM_TP_REHOOK, 0, 0); return TRUE;
    case WM_CLOSE: {
        DWORD v = 0;
        ShowWindow(w, SW_HIDE);
        if (!reg_get(L"TipShown", &v) || !v) { reg_set(L"TipShown", 1); tray(NIM_MODIFY, T(T_STILL)); }
        return 0; }
    case WM_DESTROY: tray(NIM_DELETE, NULL); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static HWND child(const wchar_t *cls, DWORD ex, DWORD style, int id) {
    return CreateWindowExW(ex, cls, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, 0, 0, 0, 0, g_main, (HMENU)(INT_PTR)id, g_inst, NULL);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    WNDCLASSEXW c = { sizeof c }; MSG m; HANDLE mx, ev, th; HWND old; RECT r, wa; HDC dc; wchar_t k[80], t[300], *sl; int h, i; DWORD v;
    (void)prev; (void)show;
    g_inst = inst;
    mx = CreateMutexW(NULL, FALSE, L"Local\\Tupsarru.Running");
    if (WaitForSingleObject(mx, 0) == WAIT_TIMEOUT) {             /* already running: bring that one up */
        DWORD pid; DWORD_PTR shown = 0;
        old = FindWindowW(APP_CLASS, NULL);
        if (old) {
            GetWindowThreadProcessId(old, &pid); AllowSetForegroundWindow(pid);
            SendMessageTimeoutW(old, WM_TP_SHOW, 0, 0, SMTO_ABORTIFHUNG, 3000, &shown);
        }
        /* not shown: it is just closing (an update, a quick restart); take over when it is gone */
        if (shown || WaitForSingleObject(mx, 5000) == WAIT_TIMEOUT) return 0;
    }
    InitializeCriticalSection(&g_cs); InitializeCriticalSection(&g_st);
    load_apps(); hk_load();
    g_lang = first_lang();
    if (reg_get(L"Mode", &v) && v < NMODE) g_mode = (int)v;
    if (reg_get(L"Var", &v) && v < NVAR) g_var = (int)v;
    dc = GetDC(NULL); g_dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(NULL, dc);
    GetModuleFileNameW(NULL, g_fontDir, MAX_PATH - 8); sl = wcsrchr(g_fontDir, L'\\'); if (sl) *sl = 0; lstrcatW(g_fontDir, L"\\fonts");
    for (i = 0; i < NVAR; i++) g_fontOk[i] = load_font(i);
    g_icOn  = LoadImageW(inst, MAKEINTRESOURCEW(IDI_ON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    g_icOff = LoadImageW(inst, MAKEINTRESOURCEW(IDI_OFF), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);

    c.hInstance = inst; c.lpfnWndProc = main_proc; c.lpszClassName = APP_CLASS;
    c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_ON)); c.hIconSm = g_icOn;
    c.hCursor = LoadCursorW(NULL, IDC_ARROW); c.hbrBackground = GetStockObject(WHITE_BRUSH);
    RegisterClassExW(&c);
    c.lpfnWndProc = toast_proc; c.lpszClassName = TOAST_CLASS; c.hbrBackground = NULL;
    RegisterClassExW(&c);
    c.lpfnWndProc = panel_proc; c.lpszClassName = PANEL_CLASS;
    RegisterClassExW(&c);
    c.lpfnWndProc = seg_proc; c.lpszClassName = SEG_CLASS; c.hCursor = LoadCursorW(NULL, IDC_HAND);
    RegisterClassExW(&c);

    g_main = CreateWindowExW(0, APP_CLASS, T(T_TITLE), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, S(620), S(640), NULL, NULL, inst, NULL);
    ImmAssociateContext(g_main, NULL);                            /* no input method while choosing a shortcut */
    g_toast   = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, TOAST_CLASS, L"", WS_POPUP, 0, 0, 10, 10, NULL, NULL, inst, NULL);
    g_seg     = child(SEG_CLASS, 0, 0, ID_SEG);    SetWindowLongPtrW(g_seg, GWLP_USERDATA, (LONG_PTR)&g_sLang);
    g_change  = child(L"BUTTON", 0, 0, ID_CHANGE);
    g_segMode = child(SEG_CLASS, 0, 0, ID_MODE);   SetWindowLongPtrW(g_segMode, GWLP_USERDATA, (LONG_PTR)&g_sMode);
    g_segVar  = child(SEG_CLASS, 0, 0, ID_VAR);    SetWindowLongPtrW(g_segVar, GWLP_USERDATA, (LONG_PTR)&g_sVar);
    g_auto    = child(L"BUTTON", 0, BS_CHECKBOX, ID_AUTORUN);
    g_fontBtn = child(L"BUTTON", 0, 0, ID_FONTDIR);
    Button_SetCheck(g_auto, autorun_get() ? BST_CHECKED : BST_UNCHECKED);
    hk_register();
    set_lang(g_lang, 0);
    /* size: what the wording needs, but never taller than the screen */
    h = measure(S(600));
    SetRect(&r, 0, 0, S(600), h); AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    h = min(r.bottom - r.top, wa.bottom - wa.top);
    { RECT p; GetWindowRect(g_main, &p);
      SetWindowPos(g_main, NULL, p.left, max(wa.top, min(p.top, wa.bottom - h)), r.right - r.left, h, SWP_NOZORDER | SWP_NOACTIVATE); }

    g_panel = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, PANEL_CLASS, T(T_APP), WS_POPUP, 0, 0, S(PW), S(140), NULL, NULL, inst, NULL);
    panel_place(1);

    g_taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated");
    note_foreground(GetForegroundWindow());
    tray(NIM_ADD, NULL);
    if (!g_hkOk) { hk_text(g_hkMods, g_hkVk, k); wsprintfW(t, T(T_LOST), k); tray(NIM_MODIFY, t); }
    SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, fg_event, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    ev = CreateEventW(NULL, TRUE, FALSE, NULL);
    th = CreateThread(NULL, 0, hook_thread, ev, 0, &g_hookTid);
    WaitForSingleObject(ev, 3000);

    if (!wcsstr(cmd, L"/tray")) show_main();
    while (!g_done && GetMessageW(&m, NULL, 0, 0) > 0) {
        if (cap_key(&m)) continue;
        if (m.hwnd == g_panel || !IsDialogMessageW(g_main, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    if (IsWindow(g_panel)) DestroyWindow(g_panel);
    if (IsWindow(g_main)) DestroyWindow(g_main);
    PostThreadMessageW(g_hookTid, WM_QUIT, 0, 0); WaitForSingleObject(th, 1000);
    ReleaseMutex(mx); CloseHandle(mx);
    return 0;
}
