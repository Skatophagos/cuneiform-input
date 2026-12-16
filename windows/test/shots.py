"""Screenshots of the window and the panel in each language (and at another scaling), to look at.
   python3 test/shots.py <out folder> [dpi]"""
import sys
from common import *
out = sys.argv[1]; dpi = sys.argv[2] if len(sys.argv) > 2 else None
subprocess.run(['pkill', '-f', APPS + '/']); time.sleep(.5)
if dpi: w('reg', 'add', r'HKCU\Control Panel\Desktop', '/v', 'LogPixels', '/t', 'REG_DWORD', '/d', dpi, '/f')
for lang, name in ((0, 'zhs'), (1, 'zht'), (2, 'en')):
    quit_(); w('reg', 'delete', r'HKCU\Software\Tupsarru', '/f'); w('reg', 'add', r'HKCU\Software\Tupsarru', '/v', 'Lang', '/t', 'REG_DWORD', '/d', str(lang), '/f')
    start('winword.exe', 'WORDT'); launch(); time.sleep(.5)
    act('WORDT'); key('ctrl+alt+x'); time.sleep(1.6); tag = name + ('-' + dpi if dpi else '')
    for mode, keys in ((0, 'szar3'), (1, '1125')):
        ctl('mode', mode); act('WORDT'); typ(keys); shot(f'{out}/{tag}-{mode}.png'); key('Escape')
    ctl('mode', 2); act('WORDT'); px, py, pw, ph = panel(); s = (int(dpi) / 96) if dpi else 1
    pad = lambda x, y: (int(px + (12 + x) * s), int(py + (64 + y) * s))
    drag(pad(30, 90), pad(150, 90)); drag(pad(90, 30), pad(91, 150)); drag(pad(140, 40), pad(110, 60), pad(140, 80)); shot(f'{out}/{tag}-2.png'); key('Escape')
    ctl('mode', 0); subprocess.run(['pkill', '-f', APPS + '/']); time.sleep(.5)
if dpi: w('reg', 'delete', r'HKCU\Control Panel\Desktop', '/v', 'LogPixels', '/f')
quit_()
