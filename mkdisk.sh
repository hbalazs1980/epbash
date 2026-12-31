#!/bin/sh
# build/epbash.img: an EXDOS disk that starts the shell (needs mtools)
#   ./mkdisk.sh [file | directory ...]     files go to /BIN, a directory goes to the root with everything in it;
#                                          no .YM and .M3U (SD package only), the English man pages and the pictures of the demo go last, if there is room
#   SIZE=720 ./mkdisk.sh                   build/epbash720.img: a 720 KB disk for a real drive (there is no room for the English man pages, EPVI, mcedit, mcview, patch, sheet, top, basc and compose)
#   SIZE=2880 ./mkdisk.sh FILE...          2.88 MB, only for the emulator: EPVI, EPZ80 and EPBA fit together
set -e
command -v mformat >/dev/null || { echo "mtools kell hozza (Manjaro: sudo pacman -S mtools)"; exit 1; }
H="$(cd "$(dirname "$0")" && pwd)"; B="$H/build"; S=${SIZE:-1440}; I="$B/epbash.img"; [ "$S" != 720 ] || I="$B/epbash720.img"
case $S in 720) C=2;; 1440|2880) C=4;; *) echo "SIZE: 720, 1440 vagy 2880"; exit 1;; esac     # (small clusters make writing very slow)
[ -f "$B/BASH.COM" ] && [ -f "$B/BASHEN.MAN" ] || "$H/build.sh"
dd if=/dev/zero of="$I" bs=1024 count=$S status=none; mformat -i "$I" -f $S -c $C ::
printf 'LOAD BASH.COM\r\n' > "$B/EXDOS.INI"
M="$H/demo/MCEDIT.MNU"; mkdir -p "$B/720"; sed 's|f:/bin;f:/epsuite|a:/bin|' "$H/demo/BASH.RC" > "$B/720/BASH.RC"     # (a floppy: the programs are on A:)
COM="$B/BASH.COM"; MAN="$B/BASH.MAN"
[ "$S" != 720 ] || { python3 "$H/tools/cut720.py" "$B/BASH.COM" "$B/bash.map" "$B/720/BASH.COM"; M=; MAN="$B/720/BASH.MAN"; COM="$B/720/BASH.COM"; }
mcopy -i "$I" "$COM" "$MAN" "$B/EXDOS.INI" "$B/720/BASH.RC" "$H/demo/MC.MNU" "$H/demo/MC.EXT" ${M:+"$M"} ::
mmd -i "$I" ::DEMO ::BIN; mcopy -i "$I" "$H"/demo/*.SH "$H"/demo/*.AWK "$H/demo/SALES.TXT" "$H"/demo/*.BAS "$H/demo/HELLO.ASM" ::DEMO
[ "$S" = 720 ] || mcopy -i "$I" "$H/demo/BOLT.CSV" "$H/demo/MINTA.ZIP" "$H"/demo/*.PT3 "$H/demo/PROBA.ASM" "$H/demo/HIBA.ASM" ::DEMO     # (some room must stay on a 720 KB disk)
for f in "$@"; do
  if [ -d "$f" ]; then mcopy -s -i "$I" "${f%/}" ::; else mcopy -i "$I" "$f" ::BIN; fi ||
    { echo "Nem fert ra (vagy nincs meg): $f"
      [ ! -e "$f" ] || [ "$S" = 2880 ] || echo "Az emulatorhoz keszulhet nagyobb lemez: SIZE=2880 ./mkdisk.sh ..."
      exit 1; }
done
[ "$S" = 720 ] || mcopy -i "$I" "$B/BASHEN.MAN" :: 2>/dev/null || echo "(az angol man oldalaknak, BASHEN.MAN, nem maradt hely)"
[ "$S" = 720 ] || mcopy -i "$I" "$H"/demo/*.PIC ::DEMO 2>/dev/null || echo "(a DEMO/*.PIC kepeknek nem maradt hely)"
mdir -i "$I" ::
