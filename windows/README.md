# Ṭupšarru for Windows

*This folder is the Windows program only. The web app is the rest of this repository: see the
[main README](../README.md) or use it online at
[koprophagos.neocities.org/cuneiform-input](https://koprophagos.neocities.org/cuneiform-input).*

Type cuneiform in any Windows program, in Word as well as in Notepad or a browser. A small panel shows the
candidates; the sign you choose is typed, as standard Unicode, into the program in front. Three ways of typing,
chosen in the panel:

- **Reading**: type a transliteration (`lugal`, `du3`, `szar3`, `a-na`) and pick from the candidates.
- **Strokes**: count the wedges and press 1 horizontal, 2 vertical, 3 oblique /, 4 oblique \\, 5 Winkelhaken.
- **Draw**: draw the sign on the panel's pad with the mouse, one wedge per stroke.

Five scripts decide which font the candidates are drawn in, and how they are ranked: Unicode reference (Noto),
Old Babylonian (Santakku), Hittite (Ullikummi A), Neo-Assyrian (Assurbanipal), Neo-Babylonian (Esagil).
The interface is in Simplified Chinese, Traditional Chinese and English.

**Download:** [Tupsarru-Setup-1.0.exe](https://github.com/Skatophagos/cuneiform-input/raw/main/windows/download/Tupsarru-Setup-1.0.exe) (2.4 MB, for 64-bit Windows 10 and 11)

The installer is not code-signed, so Windows may show a warning. Choose *More info*, then *Run anyway*. It installs
for your own account only and needs no administrator password.

## Use

Ṭupšarru starts switched off in every program. Click into the program you want to type in and press
**Ctrl+Alt+X**: the panel appears and your typing turns into cuneiform. Press it again to switch off. The shortcut
can be changed in the Ṭupšarru window.

| Reading: type | Get | |
|---|---|---|
| `lugal` Space | 𒈗 | Space or Enter takes the first candidate |
| `du` Shift+3 | 𒆕 | Shift+digit takes the n-th; ← → move, ↑ ↓ turn the page |
| `du3` Space | 𒆕 | a digit is the index (du₃); `sz` = š, `s,` = ṣ, `t,` = ṭ, `h` = ḫ, `j` = ŋ |
| `a-na` Space | 𒀀𒈾 | a hyphen or full stop enters the sign and lets you go on |
| `LUGAL`, `KAxME` | | capitals search sign names |

- **Strokes**: `112` Space gives 𒄑 in Neo-Assyrian. Order does not matter; `6` stands for any wedge. The search compares
  how many wedges of each kind a sign has, in the forms of the chosen script's font.
- **Draw**: a line for a wedge, `<` or a tap for a Winkelhaken, in any order. Click a candidate, or press Enter for the
  first one; Backspace undoes a stroke, Esc clears the pad.
- Esc cancels what is being typed. Space, Enter and Backspace go to the program as usual when nothing is being composed.
- Each program keeps its own on/off setting. Browsers go back to off when Ṭupšarru restarts, so that passwords are left
  alone. Password boxes of ordinary Windows programs are always skipped, and so is a Chinese input method while it is
  composing.
- What is typed is the standard code point. To see a period's forms in Word, install that font in Windows (the window
  has a button that opens the fonts folder) and choose it in Word.
- Nothing you type is stored or sent anywhere.

Not in this version: Old Persian and Ugaritic, the variant forms (`~b` …) and the transliteration converter of the
[web version](../README.md).

## How it relates to the web version

The sign list, the values with their period tables, the wedge codes and the ranking are the web app's own: `tools/export_index.js`
dumps its tables, `tools/mkdata.py` turns them into `src/data.c`, and `src/engine.c` is a port of its three searches.
`test/engine_check.py` runs 13,490 queries (readings, wedge counts and drawn strokes, in all five scripts) through both and
requires the same signs in the same order with the same scores.

For typing by reading alone there is also [Enmerkar](https://github.com/eggrobin/Enmerkar), a full Windows and macOS input
method for Sumero-Akkadian cuneiform. Ṭupšarru is a small keyboard utility instead, in the manner of
[ToneKey](https://github.com/Skatophagos/chinese-tonekey), which it is built on; what it adds is the search by wedges, the
drawing pad and the period fonts.

## Status

Version 1.0 has been tested in Wine on Linux: the lookup against the web app, installing, typing in the three ways into
other programs (including 120 readings in a row at 3 ms per key), the shortcut, the password and input-method rules, the
three languages and 150 % scaling. It has not yet been run on a real Windows machine or with Microsoft Word.

## Building

On Ubuntu: `sudo apt install mingw-w64 nsis python3-pil fonts-dejavu-core`, then `./build.sh`. The installer appears in `dist/`.
Regenerating `src/data.c` and `src/glyphs.c` from the web app also needs Node with Playwright and `pip install fonttools brotli`:

    node tools/export_index.js ../index.html build/index.json
    python3 tools/mkdata.py build/index.json src/data.c fonts src/glyphs.c

| File | |
|---|---|
| `src/engine.c` | the three searches, ported from `index.html` |
| `src/data.c`, `src/glyphs.c` | generated: the sign tables, and each sign's glyph numbers in the five fonts |
| `src/main.c` | keyboard, panel, tray icon, window |
| `src/lang.h` | all wording, in the three languages |
| `fonts/` | the five fonts, as published (see `fonts/README.txt` for their terms) |
| `installer/setup.nsi` | the installer |
| `download/` | the finished installer |
| `test/` | the comparison with the web app, and scripts that drive the program in Wine |

## Credits

Fonts: Noto Sans Cuneiform (SIL OFL 1.1); Assurbanipal, Esagil, Santakku and Ullikummi created by Sylvie Vanséveren,
available on the Hethitologie Portal Mainz. The program draws with them and installs nothing into Windows.

Modelled, like ToneKey, on Stefan Hagel’s [MultiKey](https://www.oeaw.ac.at/kal/multikey/). Built with the help of Claude (Anthropic).

---

### 中文簡介

Ṭupšarru 的 Windows 版：裝好以後，在 Word、記事本、瀏覽器等任何程式裡都能直接打出楔形文字。先點到要打字的程式裡，按
**Ctrl+Alt+X** 打開，螢幕上會出現一個候選小視窗；再按一次關閉。小視窗上可以選三種輸入方式（讀音、筆畫、手寫）和五種文字時期
（參考字形、古巴比倫、西臺、新亞述、新巴比倫）。介面有簡體、繁體、英文。安裝檔沒有數位簽章，Windows 可能會跳警告，選「其他資訊」
再選「仍要執行」即可。目前只在 Linux 的 Wine 裡測試過，還沒有在真正的 Windows 和 Word 上試過。
