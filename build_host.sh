#!/bin/sh
# the test build for Linux: ./hostbash
cd "$(dirname "$0")/src" && gcc -DHOST -g -O1 -Wall -Wno-unused-variable -Wno-misleading-indentation -Wno-parentheses -Wno-char-subscripts -Wno-unused-result -Wno-missing-braces -Wno-maybe-uninitialized -fsanitize=address,undefined -fno-sanitize-recover=undefined -funsigned-char -DAS_MAX=255 -o ../hostbash *.c
cd .. && grep -o '^X("[^"]*"' src/table.h | LC_ALL=C sort -c || echo "src/table.h must be sorted (bi_find)"
