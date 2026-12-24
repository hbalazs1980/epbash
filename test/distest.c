/* every instruction with several operands: dis() -> dis_ok() -> asm_line() must give the same bytes; what dis_ok() refuses must really differ; ilen() = dis()
   sed -n "/^static u8 ilen/,/^}/p" src/dasm.c > /tmp/ilen.inc
   gcc -DHOST -funsigned-char -DAS_MAX=255 -Isrc -I/tmp -o /tmp/distest test/distest.c src/z80asm.c src/z80dis.c && /tmp/distest */
#include <stdio.h>
#include <string.h>
#include "../src/z80asm.h"
typedef signed char i8;
#include "../src/z80dis.h"
static u8 m[65536]; u8 v_rd(u16 a) { return m[a]; }
static u8 pg(u16 a) { return m[(u16)(a + 0x100)]; }
u8 sym_get(char *n, u8 l, u16 *v) { return 0; } u8 sym_set(char *n, u8 l, u16 v) { return 0; }
#include "ilen.inc"
int main(void) {
  long n = 0, bad = 0, ref = 0; int a, b, c, d, i; static const u8 cs[] = { 0, 1, 5, 0x34, 0x7F, 0x80, 0xCB, 0xFE, 0xFF };
  for (a = 0; a < 256; a++) for (b = 0; b < 256; b++) for (c = 0; c < 9; c++) for (d = 0; d < 256; d += (a == 0xDD || a == 0xFD) && b == 0xCB ? 1 : 51) {
    u8 *p = m + 0x100, len, e, s, ok; char l[60], *q = l, *t; p[0] = a; p[1] = b; p[2] = cs[c]; p[3] = d; p[4] = 0;
    len = dis(0x100); ok = dis_ok(p, len); n++;
    if (ilen(0) != len) { if (bad++ < 40) printf("LEN %02X %02X: %d %d %s\n", a, b, ilen(0), len, dt); }
    *q++ = ' '; for (t = dt; *t; ) { int k = 0; while (t[k] >= '0' && t[k] <= '9' || t[k] >= 'A' && t[k] <= 'F') k++; if (t[k] == 'h' && (k == 2 || k == 4)) { *q++ = '0'; k++; } if (!k) k = 1; while (k--) *q++ = *t++; } *q = 0;
    as_pass = 2; as_pc = 0x100; e = asm_line(l); s = !e && as_n == len && !memcmp(as_out, p, len);
    if (s != ok) { if (bad++ < 40) { printf("%02X %02X %02X %02X %-20s ok %d same %d err %d:", a, b, cs[c], d, dt, ok, s, e); for (i = 0; i < as_n; i++) printf(" %02X", as_out[i]); puts(""); } }
    ref += !ok;
  }
  printf("%ld instructions, %ld kept as DB, %ld bad\n", n, ref, bad); return bad != 0;
}
