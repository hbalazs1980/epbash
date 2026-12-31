#!/usr/bin/env bash
# release.sh: everything of a release, in build/ (needs what build.sh, mkdisk.sh and docs.sh need, and zip)
#   build/epbash_sdkartya.zip        the files of the shell, for the root of a card; EPSUITE takes them from here, too
#   build/epbash.img epbash720.img   disks that start the shell
#   build/docs/EPBASH_kezikonyv.pdf  the manual
# Commit the sources first: the binary shows the git id of that commit.
set -e
cd "$(dirname "$0")"
command -v zip >/dev/null || { echo "zip kell hozza (Manjaro: sudo pacman -S zip)"; exit 1; }
[ -z "$(git status --porcelain -- src tools man demo pics hang adat)" ] || { echo "Elobb commitold a forrast."; exit 1; }
./build.sh
SIZE=720 ./mkdisk.sh; ./mkdisk.sh
./docs.sh || echo "(a PDF kezikonyv nem keszult el)"
Z="$PWD/build/epbash_sdkartya.zip"
T=$(mktemp -d); trap 'rm -r "$T"' EXIT
mcopy -s -n -m -i build/epbash.img '::*' "$T"; cp adat/OLVASS.TXT adat/GAMES.DAT build/BASHEN.MAN "$T"
mkdir -p "$T/PICS"; cp pics/*.PIC "$T/PICS"; cp demo/*.PIC demo/*.YM demo/*.M3U hang/*.EPA "$T/DEMO"
cp demo/BASH.RC "$T/BASH.RC"          # (the image of the floppy has PATH=".;a:/bin")
grep -q "^PATH=.*f:/bin" "$T/BASH.RC" || { echo "BASH.RC: PATH?"; exit 1; }
rm -f "$Z"; (cd "$T"; zip -qrX "$Z" .)
unzip -l "$Z"; grep -a -o -m1 'EPBASH [0-9.]* build [0-9]* git [0-9a-f]*' build/BASH.COM; echo "== build/epbash_sdkartya.zip"
