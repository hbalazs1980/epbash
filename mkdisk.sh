#!/bin/sh
# build/epbash.img: an EXDOS disk that starts the shell (needs mtools)
#   ./mkdisk.sh [file | directory ...]     files go to /BIN, a directory goes to the root with everything in it;
#                                          no .YM and .M3U (SD package only), the pictures of the demo go last, if there is room
#   SIZE=1440 ./mkdisk.sh ...              a 1.44 MB disk (720 KB without it)
set -e
command -v mformat >/dev/null || { echo "mtools kell hozza (Manjaro: sudo pacman -S mtools)"; exit 1; }
H="$(cd "$(dirname "$0")" && pwd)"; B="$H/build"; I="$B/epbash.img"; S=${SIZE:-720}
case $S in 720) C=2;; 1440) C=4;; *) echo "SIZE: 720 vagy 1440"; exit 1;; esac     # (small clusters make writing very slow)
[ -f "$B/BASH.COM" ] && [ -f "$B/BASH.MAN" ] || "$H/build.sh"
dd if=/dev/zero of="$I" bs=1024 count=$S status=none; mformat -i "$I" -f $S -c $C ::
printf 'LOAD BASH.COM\r\n' > "$B/EXDOS.INI"
mcopy -i "$I" "$B/BASH.COM" "$B/BASH.MAN" "$B/EXDOS.INI" "$H/demo/BASH.RC" "$H/demo/MC.MNU" "$H/demo/MC.EXT" ::
mmd -i "$I" ::DEMO ::BIN; mcopy -i "$I" "$H"/demo/*.SH "$H"/demo/*.AWK "$H/demo/SALES.TXT" "$H/demo/MINTA.ZIP" "$H"/demo/*.PT3 "$H"/demo/*.BAS "$H"/demo/*.ASM ::DEMO
for f in "$@"; do
  if [ -d "$f" ]; then mcopy -s -i "$I" "${f%/}" ::; else mcopy -i "$I" "$f" ::BIN; fi ||
    { echo "Nem fert ra: $f (720 KB-os lemeznel: SIZE=1440)"; exit 1; }
done
mcopy -i "$I" "$H"/demo/*.PIC ::DEMO 2>/dev/null || echo "(a DEMO/*.PIC kepeknek nem maradt hely)"
mdir -i "$I" ::
