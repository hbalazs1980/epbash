#!/bin/sh
# EPBASH build: build/BASH.COM   (needs: SDCC 4.6.0 (./sdcc.sh gets it), gcc, python3)
set -e
cd "$(dirname "$0")"; mkdir -p build
[ ! -x .sdcc/bin/sdcc ] || PATH="$PWD/.sdcc/bin:$PATH"           # (./sdcc.sh)
N=$(git rev-list --count HEAD 2>/dev/null || echo 0); H=$(git rev-parse --short=7 HEAD 2>/dev/null || echo none)
git diff --quiet HEAD -- src tools 2>/dev/null || H="$H+"
echo "cc version[] = \"EPBASH 1.19 build $N git $H\";" > build/version.inc
python3 tools/themes.py
python3 tools/link.py || { echo "A forditas nem sikerult. Ha TOO BIG az oka: ./sdcc.sh letolti a hivatalos SDCC 4.6.0-t, azzal belefer."; exit 1; }
python3 tools/mkman.py
python3 test/bankstr.py                  # calls which would run in a wrong code bank
ls -l build/BASH.COM
