#!/usr/bin/env bash
# kiadas/: the ready-made files of a release, kept in git (needs what build.sh and mkdisk.sh need, and zip)
#   BASH.COM BASH.MAN epbash.img epbash720.img epbash_sdkartya.zip EPBASH_kezikonyv.pdf   (EPVI.COM, EPZ80.*, JATEK.INC, GAME.INC, KIGYO.*, SNAKE.ASM, RAJZ.ASM, DRAW.ASM, HANGOK.ASM, SOUNDS.ASM, OLVASS.TXT and GAMES.DAT are its inputs; GAMES.DAT: tools/mkgames.py)
# Commit the sources first: the binary shows the git id of that commit. Then: ./release.sh && git add kiadas && git commit
set -e
cd "$(dirname "$0")"; K=kiadas
command -v zip >/dev/null || { echo "zip kell hozza (Manjaro: sudo pacman -S zip)"; exit 1; }
[ -z "$(git status --porcelain -- src tools man demo pics)" ] || { echo "Elobb commitold a forrast."; exit 1; }
./build.sh; SIZE=720 ./mkdisk.sh; ./mkdisk.sh $K/EPVI.COM
cp build/BASH.COM build/BASH.MAN build/epbash.img build/epbash720.img $K/
if ./docs.sh; then cp build/docs/EPBASH_kezikonyv.pdf $K/; else echo "(the PDF manual stays the old one)"; fi
T=$(mktemp -d); trap 'rm -r "$T"' EXIT
mcopy -s -n -m -i build/epbash.img '::*' "$T"; cp $K/OLVASS.TXT $K/GAMES.DAT "$T"; cp $K/EPZ80.* $K/JATEK.INC $K/GAME.INC "$T/BIN"; cp $K/JATEK.INC $K/GAME.INC $K/KIGYO.* $K/SNAKE.ASM $K/RAJZ.ASM $K/DRAW.ASM $K/HANGOK.ASM $K/SOUNDS.ASM "$T/DEMO"; cp -r $K/PROJEKT "$T/DEMO"; mkdir -p "$T/PICS"; cp pics/*.PIC "$T/PICS"; cp demo/*.PIC demo/*.YM demo/*.M3U "$T/DEMO"; cp hang/*.EPA "$T/DEMO"
rm -f $K/epbash_sdkartya.zip; Z="$PWD/$K/epbash_sdkartya.zip"; (cd "$T"; zip -qrX "$Z" .)
unzip -l "$Z"; cat build/version.inc
