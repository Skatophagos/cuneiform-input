"""Helpers for driving Ṭupšarru inside Wine under Xvfb. TP_WT is a folder holding: w (a wrapper that runs its
arguments in the test WINEPREFIX), tedit.exe (tedit.c), quit.exe, ctl.exe and apps/ (copies of tedit.exe under
the names of real programs). DISPLAY is the X server; the window manager must not grab keys (openbox, no bindings)."""
import os, re, shutil, subprocess, time, json
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..')
WT = os.environ.get('TP_WT', '/tmp/wt'); WINE = WT + '/w'; APPS = WT + '/apps'
env = dict(os.environ, DISPLAY=os.environ.get('DISPLAY', ':9'))
EXE = r'C:\users\root\AppData\Local\Programs\Tupsarru\Tupsarru.exe'
DN = subprocess.DEVNULL
def xd(*a): return subprocess.run(['xdotool', *map(str, a)], env=env, capture_output=True, text=True).stdout
def w(*a): return subprocess.run([WINE, 'wine', *a], capture_output=True, cwd=WT).stdout.decode('utf8', 'replace')
def spawn(*a, wait=2.5): p = subprocess.Popen([WINE, 'wine', *a], stdout=DN, stderr=DN, cwd=WT); time.sleep(wait); return p
def start(exe, title): shutil.copy(WT + '/tedit.exe', f'{APPS}/{exe}'); spawn(f'{APPS}/{exe}', title)
def wid(title): r = xd('search', '--onlyvisible', '--name', f'^{title}$').split(); return r[-1] if r else None
def act(title): i = wid(title); xd('windowactivate', '--sync', i); time.sleep(.35); return i
def key(*k): xd('key', *k); time.sleep(.45)
def typ(s, delay=20): xd('type', '--delay', delay, s); time.sleep(.5)
def dump(title): return w(WT + '/tedit.exe', 'dump', title).replace('\r', '').split('\n')
def clear(title): act(title); key('Escape'); w(WT + '/tedit.exe', 'msg', title, '3', '0'); typ('q'); key('BackSpace')   # the q makes the program notice the window
def typed(title, s, delay=20): clear(title); typ(s, delay); return dump(title)[0]
def shot(name, win=None, crop=None): subprocess.run(['import', '-window', win or 'root', *(['-crop', crop, '+repage'] if crop else []), name], env=env)
def reg(name): m = re.search(name + r'\s+REG_DWORD\s+0x([0-9a-f]+)', w('reg', 'query', r'HKCU\Software\Tupsarru', '/s')); return int(m[1], 16) if m else None
def running(): return sum('tupsarru' in l.lower() for l in w('tasklist', '/fo', 'csv').split('\n'))
def quit_(): w(WT + '/quit.exe'); time.sleep(1)
def launch(*a): spawn(EXE, *a, wait=3)
def ctl(what, n): w(WT + '/ctl.exe', what, str(n)); time.sleep(.4)
def panel():
    """(x, y, w, h) of the candidate panel if it is on screen"""
    for i in xd('search', '--onlyvisible', '--name', 'arru$').split():
        g = dict(l.split('=') for l in xd('getwindowgeometry', '--shell', i).split())
        if int(g['HEIGHT']) < 760 and int(g['WIDTH']) > 500: return int(g['X']), int(g['Y']), int(g['WIDTH']), int(g['HEIGHT'])
    return None
def click(x, y): xd('mousemove', x, y, 'click', 1); time.sleep(.45)
def drag(*pts):
    xd('mousemove', *pts[0], 'mousedown', 1); time.sleep(.08)
    for p in pts[1:]: xd('mousemove', *p); time.sleep(.06)
    xd('mouseup', 1); time.sleep(.4)
VARS = ['REF', 'OB', 'HIT', 'NA', 'NB']; _signs = None
def eng(kind, var, q):
    """what the lookup answers: the signs, best first (asks build/engtest, which engine_check.py holds to the web app)"""
    global _signs
    if _signs is None: _signs = json.load(open(ROOT + '/build/index.json', encoding='utf8'))['signs']
    line = '%s %d %s\n' % ({'read': 'R', 'stroke': 'S'}[kind], VARS.index(var), q)
    out = subprocess.run([ROOT + '/build/engtest'], input=line, capture_output=True, text=True, encoding='utf8').stdout.rstrip('\n')
    return [_signs[int(x.split('\x1f')[0])]['c'] for x in out.split('\t')[1:]]
ok = bad = 0
def check(name, got, exp):
    global ok, bad
    if got == exp: ok += 1; print('✓', name)
    else: bad += 1; print('✗', name, '\n   got', repr(got), '\n   exp', repr(exp))
def total(): print(f'—— passed {ok}, failed {bad}')
