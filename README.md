# Ṭupšarru — cuneiform IME

![Ṭupšarru: LUGAL GAL on a tablet, and LUGAL in six period fonts](cuneiform-input-card.png)

Type cuneiform **by reading** (`lugal`, `du3`, `{d}en.lil2`, `KAxME`), **by wedge count**
(1 横 horizontal · 2 竖 vertical · 3 撇 oblique / · 4 捺 oblique \ · 5 折 Winkelhaken · 6 any)
or **by drawing** the wedges on a pad, and **convert** a whole transliterated text into cuneiform line by line,
in period-specific fonts: Unicode reference (Noto), Old Babylonian (Santakku / SantakkuM),
Hittite (Ullikummi A, B, C), Neo-Assyrian (Assurbanipal + variants), Neo-Babylonian (Esagil + variants),
plus Old Persian and Ugaritic. The interface is in English and Chinese.

## Two versions
This repository holds two programs that share one sign database.

| | **Web app** | **Windows program** |
|---|---|---|
| Files | everything in this repository **outside** `windows/` | the [`windows/`](windows/) folder only |
| Use it | online at [koprophagos.neocities.org/cuneiform-input](https://koprophagos.neocities.org/cuneiform-input), or open `index.html` in a browser | install [Tupsarru-Setup-1.0.exe](https://github.com/Skatophagos/cuneiform-input/raw/main/windows/download/Tupsarru-Setup-1.0.exe) (64-bit Windows 10 and 11) |
| What it does | look up signs, copy them, convert a whole transliteration | type signs straight into Word or any other Windows program, through a small floating panel |
| Input | reading, wedge count, drawing | reading, wedge count, drawing |
| Scripts | all period fonts with their variants, Old Persian, Ugaritic | five scripts (Noto, Old Babylonian, Hittite, Neo-Assyrian, Neo-Babylonian), no variants |
| Read more | the rest of this page | [`windows/README.md`](windows/README.md) |

The web app never loads anything from `windows/`. The Windows program's sign tables are generated from the web app's
data, so when that data changes the Windows program is rebuilt from it.

The rest of this page is about the web app. It needs no build step: open `index.html` in a browser, or serve the
folder with GitHub Pages. To hand it to someone as a single file that works offline, run
`python3 tools/singlefile.py . Tupsarru.html`: it embeds the database and the fonts.

## Files (web app)
| path | what |
|---|---|
| `index.html` | the whole app (HTML/CSS/JS) |
| `data.js` | sign database: entries (names, values, list numbers, period values) and per-glyph font coverage + stroke codes |
| `fonts/` | the published fonts, converted to WOFF2 and otherwise untouched |
| `fonts/assembled/` | glyphs assembled here from per-glyph SVG exports: signs the published fonts lack (`*-Additions`) and Neo-Assyrian variant forms (`Assurbanipal-B` … `-F`). See *Published and assembled glyphs* |
| `data/sign_list.csv` | the same data as a flat table: one row per sign/sequence, list numbers (MZL, ABZ, HZL, LAK, KWU …), fonts that draw it, 5-class and 9-class stroke codes (plus arrows) and Gottstein codes per period, period values |
| `tools/` | the Python scripts that built `data.js` and the assembled fonts (OSL parser, PDF table extractor, the two wedge extractors, the SVG-to-font assembler, the Esagil slot finder, the database assembler, the single-file bundler) |
| `sources/cuneiform_search.html` | the earlier sign finder this grew out of; the build still takes 191 compounds from it. `cuneiform_search.html` at the top level now only redirects to `index.html` |

## Draw
The third input mode is a pad. Draw the sign one wedge per stroke: a line for a wedge, in any direction and from
either end; `<` or a tap for a Winkelhaken. The strokes are paired one-to-one with each glyph's detected wedges
(kind of wedge, and where its head sits both in the sign's box and among the other heads), and the glyphs are ranked
by the total cost of the best pairing. It therefore follows the forms of the period's font; a hand that differs from
the font ranks lower, and so does a glyph in which the extractor missed a wedge.

Self-test only: with strokes generated from the glyphs' own wedges (jittered, one wedge dropped in a third of the
cases, tails of random length) the right sign comes first in 80–88 % of cases and within the first five in 96–99 %,
depending on the font. Real handwriting has not been measured and will do worse.

## Convert
The *Convert* tab takes a transliteration, one tablet line per line of text, and sets it in cuneiform in the font of
the chosen period, optionally with the transliteration under each line; the result can be copied as Unicode or as
HTML with font names.

- Each sign is looked up by its value exactly as written (base and index). Nothing is guessed: a value the sign list
  does not have stays as typed and is marked.
- Understood: `ú` or `u2`, `{d}` or superscript determinatives, capitals for logograms (`GIŠ.ZÀ.MÍ`) and sign names
  (`KAxME`, `|A.ENGUR|`), `3(diš)`, bare numbers 1–60, `ak~b` for a variant form; `[ ]` and `< >` (drawn pale),
  `x`, `…`; `⸢ ⸣ # ? !` are ignored; lines starting with `@` or `&` are headings, `$` notes, `#` skipped.
- Not handled: numbers above 60, normalised (not sign-by-sign) text, Old Persian and Ugaritic.

What comes out is the transliteration spelled back in the font's standard forms. It is not a facsimile: the hand,
the spacing and the sign variants of the tablet are not in a transliteration.

## Published and assembled glyphs
Everything in `fonts/` is a published font file. Two kinds of glyph are not in those files and were put together
here from per-glyph SVG exports of the same typefaces, outlines untouched:

- 117 signs a published face lacks (Assurbanipal 99, Santakku 4, SantakkuM 4, Ullikummi A 9, Ullikummi B 1), in
  `fonts/assembled/<Name>-Additions.woff2`;
- 120 Neo-Assyrian variant forms, one face per variant level (`Assurbanipal-B` … `-F`, same code points), offered
  as `~b` … `~f`.

The app keeps the two apart. Under *Script & period* there is an option, **Include glyphs assembled from SVG
exports**, on by default. With it off the app uses the published files only: Neo-Assyrian has no `~b` … `~f`, and
the 117 signs are drawn in Noto like any other sign a period font lacks. The Hittite B/C variants and the
Neo-Babylonian `~b` forms stay, because they are in the published fonts.

Font keys in `data.js` and in the CSV's `fonts` column: `NA` Assurbanipal, `NAX` its additions, `NA1`–`NA5`
Assurbanipal-B … -F, `NB` Esagil, `NB1` Esagil's variant slots, `OB` / `OBX` Santakku and additions, `OBM` / `OBMX`
SantakkuM and additions, `HA` / `HAX`, `HB` / `HBX`, `HC` Ullikummi A, B, C and additions, `NOTO`, `OPB` Bisitun,
`OPP` Persepolis, `NOP` Noto Old Persian, `NUG` Noto Ugaritic.

## Esagil
`fonts/Esagil.woff2` is the font as published. Two things about it shape how the app uses it:

- It maps every cuneiform code point but draws 418 of them; the others are empty placeholders, which a browser would show as
  blanks. The `@font-face` rule for it therefore carries a `unicode-range` listing the drawn code points, and everything else
  falls back to Noto.
- Its 167 variant forms have no code points of their own: they sit in the font's private-use slots (U+100000 …) without names.
  `tools/esagil_pua.py` works out which slot belongs to which sign by comparing outlines with the per-glyph SVG exports, whose
  file names carry the code point. `data.js` stores the slot (`glyph[cp].a.NB1`, column `esagil_variant_slot` in the CSV); the
  app draws a `~b` form from its slot, *Copy Unicode* still gives the standard code point, and *Copy with fonts* gives the slot
  in font Esagil, which is what the font expects in a word processor.

Ten more slots are not wired up: seven ligatures for sign sequences (DIR, DUL, and variant GUN, TUR₃, BULUG₃, UDAR, DIR) and
three glyphs without a name (U+100017, U+1000BD, U+1000BE).

## Stroke codes
For Vanséveren's fonts (OB, Hittite, NA, NB) every wedge head has a small triangular counter. `tools/wedges.py` finds those
triangles, reads horizontals/verticals from the sharpest corner, and separates obliques from Winkelhaken
by how far the ink runs from the head. Codes are stored in left→right order. Known misses: small wedges
drawn without a head triangle, and signs inscribed in boxes. Old Persian and Ugaritic were coded by hand.

Noto Sans Cuneiform has merged outlines and no counters, so `tools/noto_wedges.py` works differently: every Noto wedge is one
template (a shallow concave back edge at the head, a short flat tip at the tail; a Winkelhaken is a chevron with two tips and no
back), and the script finds those backs and tips on the merged outline and pairs them along their axis. A small wedge with both
ends buried under other wedges is not found, so dense signs come out a few wedges short.
Corrections made in the app (✎ on the sign card) can be copied as JSON from *How it works*.

Gottstein mapping: a = vertical (2), b = horizontal (1), c = Winkelhaken + "\" (4, 5), d = "/" (3).

Each glyph carries two codes: `w` (5 classes, what a reader counts) and `w8` (9 classes with the head end:
7 ↗ head bottom-left, 8 ← head right, 9 ↑ head bottom, 0 ↖ head bottom-right; 3 is ↙ head top-right, 4 ↘ head top-left).
The app's "head direction" switch matches on `w8`; off, 7 8 9 0 fold into 3 1 2 4. Both readings of a glyph are
accepted either way, so a reversed head counted as a Winkelhaken still finds its sign. `tools/survey.py` prints the
distribution of the nine directions per font.

## Rebuilding
The scripts in `tools/` read their inputs from `sources/` and write to `build/`. Apart from the earlier sign finder the
inputs are not in this repository: the published TTFs (`sources/fonts/`), the per-glyph SVG sets (`sources/svg/`) and the
Noto Sans Cuneiform UFO (`sources/noto-cuneiform/`); ORACC's `osl.asl` and the sign-table PDFs are passed to `osl.py` and
`pdftable.py` as arguments.

## Sources
- ORACC OSL `osl.asl` (CC0), git 5643df3, 2026-11-03 — names, values, list numbers, forms, compounds.
- Unicode 18.0 — incl. Archaic Cuneiform Numerals U+12550–1268F (no bundled font draws them yet).
- Sylvie Vanséveren's fonts and sign tables from the Hethitologie-Portal Mainz page "Unicode Cuneiform" (https://www.hethport.uni-wuerzburg.de/cuneifont/, cite as S. Vanséveren, hethiter.net/: Unicode Cuneiform, 2021-09-10), and per-glyph SVG exports of the same typefaces.
- Her sign tables shipped with the fonts — NA / OB / Hittite period values, HZL numbers, Ullikummi B/C variants, Hittite PUA U+100000–10000A.
- 191 compounds kept from the earlier sign finder (Šašková list), readings unverified.

## Licences
- Noto Sans Cuneiform / Ugaritic / Old Persian: SIL Open Font License 1.1.
- Assurbanipal, Esagil, Santakku, SantakkuM, Ullikummi A–C, Bisitun, Persepolis: © Sylvie Vanséveren. Terms on the Hethitologie-Portal page: free for academic research, publications and websites; no modified redistribution, no commercial use; credit "Fonts created by Sylvie Vanséveren, available on the Hethitologie Portal Mainz". The files in `fonts/` are format conversions (TTF to WOFF2) of the published fonts and nothing else.
- `fonts/assembled/` is a different case: those files were put together here from her glyph outlines and are not fonts she published. Her terms forbid distributing modified versions, and she has not been asked whether these count as one. That is why they sit in a folder of their own and the app runs without them (option above); they will be taken down if she objects.
- The Ugaritic 3 legacy fonts (Rosenbaum, shareware, embedding restricted) are not included.
