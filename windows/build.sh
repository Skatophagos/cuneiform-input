#!/bin/sh
# Needs: mingw-w64, nsis, python3 + pillow. Produces build/Tupsarru.exe and dist/Tupsarru-Setup-1.0.exe
# src/data.c and src/glyphs.c are generated (tools/export_index.js, tools/mkdata.py) and kept in the repository.
set -e
cd "$(dirname "$0")"; mkdir -p build dist
python3 src/mkicon.py build
x86_64-w64-mingw32-windres -c 65001 -I src src/app.rc build/app.o
x86_64-w64-mingw32-gcc -municode -mwindows -Os -s -static -Wall -Wextra -Wno-missing-field-initializers $CFLAGS -o build/Tupsarru.exe src/main.c src/engine.c src/data.c src/glyphs.c build/app.o -limm32 -lshell32 -ladvapi32 -lgdi32 -luser32
[ -f installer/setup.nsi ] && makensis -V2 -INPUTCHARSET UTF8 installer/setup.nsi || true
