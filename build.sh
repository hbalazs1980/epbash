#!/bin/sh
# EPBASH build: build/BASH.COM   (needs: SDCC 4.6.0 (./sdcc.sh gets it), gcc, python3)
set -e
cd "$(dirname "$0")"; mkdir -p build
[ ! -x .sdcc/bin/sdcc ] || PATH="$PWD/.sdcc/bin:$PATH"           # (./sdcc.sh)
N=$(git rev-list --count HEAD 2>/dev/null || echo 0); H=$(git rev-parse --short=7 HEAD 2>/dev/null || echo none)
git diff --quiet HEAD -- src tools 2>/dev/null || H="$H+"
echo "cc version[] = \"EPBASH 1.22 build $N git $H\";" > build/version.inc
python3 tools/themes.py; python3 tools/comps.py
r=0; python3 tools/link.py || r=$?
if [ $r = 3 ] && [ ! -x .sdcc/bin/sdcc ]; then       # too big: the official compiler makes shorter code than some others
  echo "== A telepitett SDCC hosszabb kodot keszit, nem fer be. Letoltom a hivatalosat a .sdcc/ mappaba, es ujraforditom azzal."
  ./sdcc.sh; PATH="$PWD/.sdcc/bin:$PATH"; r=0; python3 tools/link.py || r=$?
fi
[ $r = 0 ] || { echo "A forditas nem sikerult."; exit 1; }
python3 tools/mkman.py
python3 test/bankstr.py                  # calls which would run in a wrong code bank
ls -l build/BASH.COM
