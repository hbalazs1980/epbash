#!/usr/bin/env bash
# EPBASH indítása az ep128emu emulátorban, az epbash.img lemezképről (512 KB RAM, EXDOS).
#
#   ./epbash.sh                 indítás
#   ./epbash.sh fajl mappa...   előbb a fájlokat a lemezkép /BIN könyvtárába, a mappákat a gyökerébe másolja (mtools kell hozzá)
#   EP_B=masik.img ./epbash.sh  második lemez a B: meghajtóba
#
# Az epbash.img legyen e mellett a fájl mellett. Az emulátor helye: ~/ep128emu (más hely: EP128EMU=/hol/van).
# RAM: EP_RAM=1600 ./epbash.sh (a bekapcsolási memóriateszt így kb. 75 másodperc)     amerikai billentyűzet: EP_KBD=US ./epbash.sh
set -eu
DIR="$(cd "$(dirname "$0")" && pwd)"; IMG="$DIR/epbash.img"; for d in build kiadas; do [ -f "$IMG" ] || IMG="$DIR/$d/epbash.img"; done
BASE="${EP128EMU:-$HOME/ep128emu}"; C="$BASE/share/ep128emu/config"
[ -f "$IMG" ] || { echo "Nincs meg az epbash.img. Tedd ide: $DIR"; exit 1; }
[ -x "$BASE/bin/ep128emu" ] || { echo "Nincs meg az emulátor: $BASE/bin/ep128emu"; exit 1; }
if [ $# -gt 0 ]; then
  command -v mcopy >/dev/null || { echo "Ehhez az mtools csomag kell:  sudo pacman -S mtools"; exit 1; }
  for f in "$@"; do
    if [ -d "$f" ]; then mcopy -s -o -i "$IMG" "${f%/}" ::; else mcopy -o -i "$IMG" "$f" ::BIN; fi
  done
fi
exec "$BASE/bin/ep128emu" -ep128 -cfg "$C/ep128uk/EP_128k_EXDOS.cfg" -cfg "$C/EP_Keyboard_${EP_KBD:-HU}.cfg" \
     memory.ram.size="${EP_RAM:-512}" floppy.a.imageFile="$IMG" floppy.b.imageFile="${EP_B:+$(realpath "$EP_B")}"
