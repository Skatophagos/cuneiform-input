"""Installing over a running copy, and removing."""
from common import *
INSTALLER = os.path.abspath(ROOT + '/dist/Tupsarru-Setup-1.0.exe'); DIR = r'C:\users\root\AppData\Local\Programs\Tupsarru'
quit_(); w('reg', 'delete', r'HKCU\Software\Tupsarru', '/f'); subprocess.run(['pkill', '-f', APPS + '/']); time.sleep(1)
w(INSTALLER, '/S'); time.sleep(4); launch('/tray'); check('running after the first install', running(), 1)
start('winword.exe', 'WORDT'); act('WORDT'); key('ctrl+alt+x'); king = eng('read', 'NA', 'lugal')[0]; check('types', typed('WORDT', 'lugal '), king)
w(INSTALLER, '/S'); time.sleep(5); check('the installer closes the running copy', running(), 0)
launch('/tray'); check('after installing again Word is still on', typed('WORDT', 'lugal '), king)
unreg = w('reg', 'query', r'HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\Tupsarru')
check('listed under installed programs', 'DisplayName' in unreg and 'UninstallString' in unreg, True)
w(DIR + r'\Uninstall.exe', '/S'); time.sleep(5)
check('removing closes it', running(), 0)
check('and leaves no files', 'Tupsarru.exe' in w('cmd', '/c', 'dir', DIR) or 'fonts' in w('cmd', '/c', 'dir', DIR), False)
check('nor settings', 'Tupsarru' in w('reg', 'query', r'HKCU\Software\Tupsarru') or 'Tupsarru' in w('reg', 'query', r'HKCU\Software\Microsoft\Windows\CurrentVersion\Run'), False)
check('typing is plain again', typed('WORDT', 'lugal '), 'lugal ')
subprocess.run(['pkill', '-f', APPS + '/']); total()
