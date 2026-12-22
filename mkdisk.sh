#!/bin/sh
# build/epbash.img: a 720 KB EXDOS disk that starts the shell (needs mtools); more files can be given
set -e
command -v mformat >/dev/null || { echo "mtools kell hozza (Manjaro: sudo pacman -S mtools)"; exit 1; }
cd "$(dirname "$0")"; I=build/epbash.img
[ -f build/BASH.COM ] || ./build.sh
dd if=/dev/zero of=$I bs=1024 count=720 status=none; mformat -i $I -f 720 ::
printf 'LOAD BASH.COM\r\n' > build/EXDOS.INI
mcopy -i $I build/BASH.COM build/EXDOS.INI demo/BASH.RC ::
mmd -i $I ::DEMO ::BIN; mcopy -i $I demo/*.SH demo/SALES.TXT ::DEMO
for f in "$@"; do mcopy -i $I "$f" ::BIN; done
mdir -i $I ::
