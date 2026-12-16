"""Giving way to a Chinese input method. Wine has none, so tedit.c plays its part: needs a Ṭupšarru
built with -DTP_TEST_IME as $TP_WT/apps/TupsarruTest.exe, with the fonts folder beside it."""
from common import *
quit_(); w('reg', 'delete', r'HKCU\Software\Tupsarru', '/f'); spawn(f'{APPS}/TupsarruTest.exe', '/tray', wait=3)
start('winword.exe', 'IMET'); act('IMET'); key('ctrl+alt+x'); king = eng('read', 'NA', 'lugal')[0]
for name, o, m, exp in (('Chinese mode (Microsoft Pinyin, 1025): left alone', 1, 1025, 'lugal '), ('its English mode (0): ours', 1, 0, king), ('English mode (1024): ours', 1, 1024, king),
                        ('back to Chinese: left alone', 1, 1025, 'lugal '), ('input method off: ours', 0, 0, king)):
    w(WT + '/tedit.exe', 'setime', 'IMET', '0', '0'); clear('IMET'); w(WT + '/tedit.exe', 'setime', 'IMET', str(o), str(m)); typ('lugal '); check(name, dump('IMET')[0], exp)
quit_(); subprocess.run(['pkill', '-f', APPS + '/winword']); total()
