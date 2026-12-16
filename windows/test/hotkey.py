"""Choosing a shortcut: refused, allowed, remembered. English interface, window at its default place."""
from common import *
quit_(); w('reg', 'delete', r'HKCU\Software\Tupsarru', '/f'); w('reg', 'add', r'HKCU\Software\Tupsarru', '/v', 'Lang', '/t', 'REG_DWORD', '/d', '2', '/f')
subprocess.run(['pkill', '-f', APPS + '/']); time.sleep(1)
start('winword.exe', 'WORDT'); launch(); T = 'Ṭupšarru Cuneiform Input'; king = eng('read', 'NA', 'lugal')[0]
def main(): return next(i for i in xd('search', '--onlyvisible', '--name', 'Cuneiform Input$').split())
def change():
    i = main(); xd('windowactivate', '--sync', i); time.sleep(.4)
    g = dict(l.split('=') for l in xd('getwindowgeometry', '--shell', i).split()); click(int(g['X']) + 316, int(g['Y']) + 63); return i
check('off at first', typed('WORDT', 'lugal '), 'lugal ')
key('ctrl+alt+x'); check('the default shortcut switches on', typed('WORDT', 'lugal '), king); key('ctrl+alt+x'); check('and off', typed('WORDT', 'lugal '), 'lugal ')
i = change(); shot(WT + '/h1.png', i)
key('ctrl+c'); check('Ctrl+C is refused', reg('Hotkey'), None)
key('k'); check('a single letter is refused', reg('Hotkey'), None)
key('ctrl+alt+k'); check('Ctrl+Alt+K is taken', reg('Hotkey'), (3 << 16) | ord('K')); shot(WT + '/h2.png', i)
act('WORDT'); key('ctrl+alt+x'); check('the old shortcut no longer works', typed('WORDT', 'lugal '), 'lugal ')
key('ctrl+alt+k'); check('the new one does', typed('WORDT', 'lugal '), king)
quit_(); launch('/tray'); check('and is remembered after a restart', (typed('WORDT', 'lugal '), reg('Hotkey')), (king, (3 << 16) | ord('K')))
quit_(); check('quits cleanly', running(), 0)
w('reg', 'delete', r'HKCU\Software\Tupsarru', '/v', 'Hotkey', '/f'); subprocess.run(['pkill', '-f', APPS + '/']); total()
