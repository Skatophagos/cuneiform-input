engine_check.py  the C lookup against the web app's answers (no Windows needed): build/engtest, build/index.json,
                 build/queries.json and build/ref.json come from tools/export_index.js (see ../README.md)
typing.py        installs the program and types into other programs: reading, strokes, drawing, speed, what is kept
hotkey.py        choosing a shortcut
ime.py           giving way to a Chinese input method (needs a build with -DTP_TEST_IME)
install.py       installing over a running copy, removing
shots.py         screenshots in the three languages, optionally at another scaling

The last five run Ṭupšarru in Wine under Xvfb; common.py says what they expect in $TP_WT (a wrapper `w` that runs
its arguments in the test WINEPREFIX with a clean environment, tedit.exe, quit.exe, ctl.exe, apps/). Window manager:
openbox without key bindings (otherwise it swallows the shortcuts).
