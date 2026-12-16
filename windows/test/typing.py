"""Installs Ṭupšarru in Wine and types into stand-in programs: everything off at first, then reading,
strokes and drawing, the keys that must not confuse it, speed, what is remembered. See common.py for the set-up."""
import random, sys
from common import *
INSTALLER = os.path.abspath(ROOT + '/dist/Tupsarru-Setup-1.0.exe')
quit_(); w('reg', 'delete', r'HKCU\Software\Tupsarru', '/f'); subprocess.run(['pkill', '-f', APPS + '/']); time.sleep(1)
w(INSTALLER, '/S'); time.sleep(4)
check('installed', 'Tupsarru.exe' in w('cmd', '/c', 'dir', r'C:\users\root\AppData\Local\Programs\Tupsarru'), True)
check('fonts installed next to it', sum(n in w('cmd', '/c', 'dir', r'C:\users\root\AppData\Local\Programs\Tupsarru\fonts') for n in ('Assurbanipal.ttf', 'Esagil.ttf', 'Santakku.ttf', 'UllikummiA.ttf', 'NotoSansCuneiform-Regular.ttf')), 5)
launch('/tray')
for exe in ('winword', 'notepad', 'chrome'):
    n = exe + '.exe'; t = 'OFF' + exe[:4].upper(); start(n, t); check('off at first: ' + n, typed(t, 'lugal '), 'lugal ')
    if exe != 'winword': subprocess.run(['pkill', '-f', f'{APPS}/{n}']); time.sleep(.4)
W = 'OFFWINW'; act(W); check('no panel while off', panel(), None)
key('ctrl+alt+x'); check('panel appears when switched on', panel() is not None, True)
top = lambda q, var='NA', kind='read': eng(kind, var, q)

# --- reading
ctl('mode', 0); ctl('var', 3)
check('szar3 + space', typed(W, 'szar3 '), top('szar3')[0])
check('a-na: the hyphen enters the sign', typed(W, 'a-na '), top('a')[0] + top('na')[0])
check('e2.gal: so does the full stop', typed(W, 'e2.gal '), top('e2')[0] + top('gal')[0])
check('du3, and Enter instead of space', (clear(W), typ('du3'), key('Return'), dump(W)[0])[-1], top('du3')[0])
check('capitals search names', typed(W, 'LUGAL '), top('LUGAL')[0])
check('s, for the emphatic', typed(W, 's,a '), top('s,a')[0])
check('Shift+2 takes the second', (clear(W), typ('du'), key('shift+2'), dump(W)[0])[-1], top('du')[1])
check('right arrow twice, then space', (clear(W), typ('du'), key('Right', 'Right'), key('space'), dump(W)[0])[-1], top('du')[2])
check('next page, then space', (clear(W), typ('a'), key('Next'), key('space'), dump(W)[0])[-1], top('a')[9])
check('backspace edits what is typed', (clear(W), typ('dux'), key('BackSpace'), typ('3 '), dump(W)[0])[-1], top('du3')[0])
check('Esc cancels, the next space is a space', (clear(W), typ('lugal'), key('Escape'), typ(' x'), key('Escape'), dump(W)[0])[-1], ' ')
check('space after a sign is a real space', typed(W, 'a  na '), top('a')[0] + ' ' + top('na')[0])
check('digits alone are left alone', typed(W, '12 '), '12 ')
check('a Ctrl combination ends the composition', (clear(W), typ('lu'), key('ctrl+Home'), typ('gal '), dump(W)[0])[-1], top('gal')[0])
i = wid(W); clear(W); typ('lu'); xd('mousemove', '--window', i, 300, 200, 'click', 1); time.sleep(.3); typ('gal ')
check('so does a click in the document', dump(W)[0], top('gal')[0])
clear(W); w(WT + '/tedit.exe', 'msg', W, '1', '1'); typ('lugal '); check('password box left alone', dump(W)[1], 'lugal '); w(WT + '/tedit.exe', 'msg', W, '1', '0')
clear(W); key('Caps_Lock'); [xd('key', k) for k in 'lugal']; key('space'); key('Caps_Lock'); check('Caps Lock gives capitals', dump(W)[0], top('LUGAL')[0])
diff = next(q for q in ('tum', 'szum', 'qa', 'pi', 'tu', 'sza', 'u', 'be', 'ia', 'ur', 'sa', 'mi') if top(q, 'OB')[0] != top(q, 'NA')[0] or top(q, 'OB')[1] != top(q, 'NA')[1])
ctl('var', 1); check('another script, another ranking (%s)' % diff, (clear(W), typ(diff), key('shift+2'), typ(diff + ' '), dump(W)[0])[-1], top(diff, 'OB')[1] + top(diff, 'OB')[0]); ctl('var', 3)

# --- strokes
ctl('mode', 1)
check('112 + space', typed(W, '112 '), top('112', kind='stroke')[0])
check('6 stands for any wedge', typed(W, '1162 '), top('11?2', kind='stroke')[0])
check('Shift+3 takes the third', (clear(W), typ('1125'), key('shift+3'), dump(W)[0])[-1], top('1125', kind='stroke')[2])
check('7 8 9 0 are ignored', typed(W, '1172 '), top('112', kind='stroke')[0])
check('a letter ends it and is typed', typed(W, '11k'), 'k')

# --- drawing
ctl('mode', 2); act(W); clear(W); px, py, pw, ph = panel(); cw = (pw - 24 - 58) // 9
pad = lambda x, y: (px + 12 + x, py + 64 + y); cand = lambda i: (px + 12 + i * cw + cw // 2, py + ph - 39)
drag(pad(30, 90), pad(90, 90), pad(150, 90)); key('Return'); check('one horizontal stroke, Enter', dump(W)[0], '\U00012038')
clear(W); drag(pad(30, 90), pad(150, 90)); drag(pad(90, 30), pad(91, 150)); shot(WT + '/draw.png'); click(*cand(0)); a = dump(W)[0]
check('horizontal + vertical, click the first candidate', a in ('\U00012047', '\U00012226'), True)
clear(W); drag(pad(30, 90), pad(150, 90)); drag(pad(90, 30), pad(91, 150)); click(*cand(1)); b = dump(W)[0]
check('clicking the second candidate gives another sign', b != a and len(b) == 1, True)
clear(W); drag(pad(30, 90), pad(150, 90)); drag(pad(90, 30), pad(91, 150)); key('BackSpace'); key('Return'); check('Backspace undoes a stroke', dump(W)[0], '\U00012038')
clear(W); drag(pad(30, 90), pad(150, 90)); drag(pad(90, 30), pad(91, 150)); click(px + 221, py + 79); key('Return'); check('so does the Undo button', dump(W)[0], '\U00012038')
clear(W); drag(pad(30, 90), pad(150, 90)); click(px + 300, py + 79); typ('k'); key('Return'); check('Clear empties the pad; keys type as usual', dump(W)[:2], ['k', ''])
clear(W); click(*pad(90, 90)); key('Return'); check('a tap is a Winkelhaken', dump(W)[0], '\U0001230b')
clear(W); drag(pad(120, 40), pad(60, 90), pad(120, 140)); key('Return'); check('so is a < drawn in one stroke', dump(W)[0], '\U0001230b')
i = wid(W); clear(W); drag(pad(30, 90), pad(150, 90)); xd('mousemove', '--window', i, 300, 200, 'click', 1); time.sleep(.3); key('Return'); check('strokes survive a click in the document', dump(W)[0], '\U00012038')

# --- off again
ctl('mode', 0); act(W); key('ctrl+alt+x'); check('panel goes when switched off', panel(), None); check('and typing is plain again', typed(W, 'lugal '), 'lugal '); key('ctrl+alt+x')

# --- speed: readings typed fast must come out complete and in order
vals = [q for q in ('a na szar3 lugal e2 gal du3 an ki en lil2 dumu mu szu ti il2 ba ab bi be bu um ma me mi ra ri ru sza sze szi ta te tu ul ur usz za zi zu qa tum').split() if top(q)]
random.seed(7)
for delay in (30, 10, 3):
    toks = [random.choice(vals) for _ in range(120)]
    clear(W); typ(' '.join(toks) + ' ', delay); time.sleep(3); got = dump(W)[0]; exp = ''.join(top(t)[0] for t in toks)
    check(f'120 readings in a row, {delay} ms per key', got, exp)

# --- browsers forget, the others remember; the settings are kept
start('chrome.exe', 'CHROMET'); act('CHROMET'); key('ctrl+alt+x'); check('a browser can be switched on', typed('CHROMET', 'lugal '), top('lugal')[0])
ctl('mode', 1); ctl('var', 4)
quit_(); launch('/tray'); time.sleep(1)
check('after a restart the browser is off again', typed('CHROMET', 'lugal '), 'lugal '); check('Word is still on, in the way of typing and script chosen before', typed(W, '112 '), top('112', 'NB', 'stroke')[0])
check('settings kept', (reg('Mode'), reg('Var')), (1, 4))
ctl('mode', 0); ctl('var', 3)
subprocess.run(['pkill', '-f', APPS + '/']); total()
