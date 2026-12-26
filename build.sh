#!/bin/sh
# EPBASH build: build/BASH.COM   (needs: sdcc 4.2+, gcc, python3)
set -e
cd "$(dirname "$0")"; mkdir -p build
N=$(git rev-list --count HEAD 2>/dev/null || echo 0); H=$(git rev-parse --short=7 HEAD 2>/dev/null || echo none)
git diff --quiet HEAD -- src tools 2>/dev/null || H="$H+"
echo "cc version[] = \"EPBASH 1.16.1 build $N git $H\";" > build/version.inc
python3 tools/themes.py; python3 tools/link.py; python3 tools/mkman.py
python3 test/bankstr.py                  # calls which would run in a wrong code bank
ls -l build/BASH.COM
