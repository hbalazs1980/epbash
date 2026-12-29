#!/usr/bin/env bash
# kiadas/: the ready-made files of a release, kept in git (needs what build.sh and mkdisk.sh need, and zip)
#   BASH.COM BASH.MAN epbash.img epbash720.img epbash_sdkartya.zip EPBASH_kezikonyv.pdf   (EPVI.COM, EPZ80.*, EPBA.*, the .BAS samples, JATEK.INC, GAME.INC, KIGYO.*, SNAKE.ASM, RAJZ.ASM, DRAW.ASM, HANGOK.ASM, SOUNDS.ASM, OLVASS.TXT and GAMES.DAT are its inputs; GAMES.DAT: tools/mkgames.py)
# Commit the sources first: the binary shows the git id of that commit. Then: ./release.sh && git add kiadas verziok.txt && git commit
#   ./release.sh csomag        no compiling: the package again, around the BASH.COM which is in kiadas/ (another EPVI, EPZ80 or EPBA)
set -e
cd "$(dirname "$0")"; K=kiadas
command -v zip >/dev/null || { echo "zip kell hozza (Manjaro: sudo pacman -S zip)"; exit 1; }
[ -z "$(git status --porcelain -- src tools man demo pics)" ] || { echo "Elobb commitold a forrast."; exit 1; }
# A file copied here as epz80.com is another file than EPZ80.COM on Linux: the one with the small letters is the new one, it takes the place of the old one
for f in "$K"/*; do
  n=$(basename "$f"); u=$(printf %s "$n" | tr a-z A-Z)
  case $u in EPVI.COM|EPZ80.COM|EPZ80.DAT|EPZ80.CFG|EPBA.COM|EPBA.DAT|EPBA.CFG|EPINFO.COM|EPINFO.DAT|EPINFO.CFG|*.BAS|JATEK.INC|GAME.INC|KIGYO.ASM|KIGYO.COM|SNAKE.ASM|RAJZ.ASM|DRAW.ASM|HANGOK.ASM|SOUNDS.ASM|OLVASS.TXT|GAMES.DAT) ;; *) continue;; esac
  [ "$n" = "$u" ] || { mv -f "$f" "$K/$u"; echo "== $K/$n -> $K/$u (az uj fajl a regi helyere kerult)"; }
done
for p in EPZ80 EPBA; do
  c=$(git status --porcelain -- $K/$p.COM); d=$(git status --porcelain -- $K/$p.DAT)
  if [ -n "$c" ] && [ -z "$d" ]; then echo "== FIGYELEM: az $p.COM uj, az $p.DAT a regi. A ketto csak egyutt jo, masold be a .DAT-ot is."; fi
done
if [ "${1:-}" != csomag ]; then
  if ./build.sh; then
    SIZE=720 ./mkdisk.sh; ./mkdisk.sh $K/EPVI.COM $(ls $K/EPINFO.* 2>/dev/null)
    cp build/BASH.COM build/BASH.MAN build/epbash.img build/epbash720.img $K/
  else                                  # the ready-made shell is as good, if it was made of these sources
    g=$(grep -a -o -m1 'build [0-9]* git [0-9a-f]*' $K/BASH.COM | head -n1 | sed 's/.* //')
    git diff --quiet "$g" -- src 2>/dev/null || { echo "== Nem keszult csomag: a forras ujabb, mint a kesz $K/BASH.COM, ezert le kell forditani."; exit 1; }
    echo "== A mar kesz $K/BASH.COM kerul a csomagba, ugyanebbol a forrasbol keszult."; set -- csomag
  fi
fi
if [ "${1:-}" = csomag ]; then
  python3 tools/comps.py $K/BASH.COM; mkdir -p build; cp $K/BASH.COM $K/BASH.MAN build/; ./mkdisk.sh $K/EPVI.COM $(ls $K/EPINFO.* 2>/dev/null); cp build/epbash.img $K/
fi
if ./docs.sh; then cp build/docs/EPBASH_kezikonyv.pdf $K/; else echo "(the PDF manual stays the old one)"; fi
T=$(mktemp -d); trap 'rm -r "$T"' EXIT
mcopy -s -n -m -i build/epbash.img '::*' "$T"; cp $K/OLVASS.TXT $K/GAMES.DAT "$T"; for f in $K/EPINFO.*; do [ ! -f "$f" ] || cp "$f" "$T/BIN"; done; cp $K/EPZ80.* $K/EPBA.* $K/JATEK.INC $K/GAME.INC "$T/BIN"; cp $K/JATEK.INC $K/GAME.INC $K/KIGYO.* $K/SNAKE.ASM $K/RAJZ.ASM $K/DRAW.ASM $K/HANGOK.ASM $K/SOUNDS.ASM $K/*.BAS "$T/DEMO"; cp -r $K/PROJEKT "$T/DEMO"; mkdir -p "$T/PICS"; cp pics/*.PIC "$T/PICS"; cp demo/*.PIC demo/*.YM demo/*.M3U "$T/DEMO"; cp hang/*.EPA "$T/DEMO"
rm -f $K/epbash_sdkartya.zip; Z="$PWD/$K/epbash_sdkartya.zip"; (cd "$T"; zip -qrX "$Z" .)
unzip -l "$Z"; grep -a -o -m1 'EPBASH [0-9.]* build [0-9]* git [0-9a-f]*' $K/BASH.COM; echo "== $K/epbash_sdkartya.zip"
