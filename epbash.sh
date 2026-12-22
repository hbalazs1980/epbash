#!/usr/bin/env bash
# EPBASH indítása az ep128emu emulátorban, az epbash.img lemezképről (512 KB RAM, EXDOS).
#
#   ./epbash.sh                 indítás
#   ./epbash.sh fajl1 fajl2...  előbb a megadott fájlokat a lemezkép /BIN könyvtárába másolja (kell hozzá: mtools)
#
# Az epbash.img legyen e mellett a fájl mellett. Az emulátor helye: ~/ep128emu (más hely: EP128EMU=/hol/van).
# RAM: EP_RAM=1600 ./epbash.sh (a bekapcsolási memóriateszt így kb. 75 másodperc)     amerikai billentyűzet: EP_KBD=US ./epbash.sh
set -eu
DIR="$(cd "$(dirname "$0")" && pwd)"; IMG="$DIR/epbash.img"; [ -f "$IMG" ] || IMG="$DIR/build/epbash.img"
BASE="${EP128EMU:-$HOME/ep128emu}"; C="$BASE/share/ep128emu/config"
[ -f "$IMG" ] || { echo "Nincs meg az epbash.img. Tedd ide: $DIR"; exit 1; }
[ -x "$BASE/bin/ep128emu" ] || { echo "Nincs meg az emulátor: $BASE/bin/ep128emu"; exit 1; }
if [ $# -gt 0 ]; then
  command -v mcopy >/dev/null || { echo "Ehhez az mtools csomag kell:  sudo pacman -S mtools"; exit 1; }
  mcopy -o -i "$IMG" "$@" ::BIN
fi
exec "$BASE/bin/ep128emu" -ep128 -cfg "$C/ep128uk/EP_128k_EXDOS.cfg" -cfg "$C/EP_Keyboard_${EP_KBD:-HU}.cfg" \
     memory.ram.size="${EP_RAM:-512}" floppy.a.imageFile="$IMG"
