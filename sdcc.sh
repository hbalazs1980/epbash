#!/bin/sh
# sdcc.sh: the official SDCC 4.6.0 for Linux (x86-64) into .sdcc/ (about 21 MB to download); build.sh then uses that one.
# The program fills its places in the memory nearly to the last byte, and the SDCC of some distributions makes longer code ("TOO BIG").
# Nothing is installed on the system; to take it away: rm -r .sdcc
set -e
cd "$(dirname "$0")"
F=sdcc-4.6.0-amd64-unknown-linux2.5.tar.bz2; S=f6b929c62ed3082a26087885e0f1f9bf41878602ef1f57e40b11b4a01bf4f366
[ ! -x .sdcc/bin/sdcc ] || { echo "Mar megvan: .sdcc/"; exit 0; }
[ "$(uname -m)" = x86_64 ] || { echo "Ez a csomag csak x86-64-es Linuxra jo."; exit 1; }
T=$(mktemp -d); trap 'rm -r "$T"' EXIT
curl -fL -o "$T/$F" "https://sourceforge.net/projects/sdcc/files/sdcc-linux-amd64/4.6.0/$F/download"
echo "$S  $T/$F" | sha256sum -c - || { echo "A letoltott fajl hibas."; exit 1; }
tar xjf "$T/$F" -C "$T"; mv "$T/sdcc-4.6.0" .sdcc
.sdcc/bin/sdcc --version | head -1; echo "Kesz. Most: ./build.sh vagy ./release.sh"
