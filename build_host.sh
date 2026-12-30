#!/bin/sh
# the test build for Linux: ./hostbash (only what has changed is compiled again)
cd "$(dirname "$0")"; mkdir -p build/host; python3 tools/mkrt.py || exit 1          # (the library of basc)
cat > build/host/cc.sh <<'X'
o=build/host/$(basename "$1" .c).o
[ "$o" -nt "$1" ] && [ -z "$(find src build/*.inc build_host.sh -name '*.h' -newer "$o" -o -name '*.inc' -newer "$o" -o -name build_host.sh -newer "$o")" ] && exit 0
gcc -DHOST -g -O1 -Wall -Wno-unused-variable -Wno-misleading-indentation -Wno-parentheses -Wno-char-subscripts -Wno-unused-result -Wno-missing-braces -Wno-maybe-uninitialized -fsanitize=address,undefined -fno-sanitize-recover=undefined -funsigned-char -DAS_MAX=255 -c -o "$o" "$1" || { rm -f "$o"; exit 255; }
X
ls src/*.c | xargs -P "$(nproc)" -n 1 sh build/host/cc.sh || exit 1
gcc -fsanitize=address,undefined -o hostbash $(ls src/*.c | sed 's|src/\(.*\)\.c|build/host/\1.o|')
grep -o '^X("[^"]*"' src/table.h | LC_ALL=C sort -c || echo "src/table.h must be sorted (bi_find)"
