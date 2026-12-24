/* names from archives (zip.c, tar.c) */
#include "sh.h"
#include "zip.h"
/* a name for the EXDOS: 8.3, small letters; .. and the drive are left out. 1: it had to be changed */
u8 BANKED(short_)(cc *p, char *d) {
  char *o = d; cc *e, *x; u8 n, ch = 0, c;
  while (*p) {
    while (*p == '/' || *p == '\\') p++;
    for (e = p, x = 0; *e && *e != '/' && *e != '\\'; e++) if (*e == '.' && e > p) x = e;
    if (e == p) break;
    if (o != d && o[-1] != '/') *o++ = '/';
    if ((e - p == 1 && *p == '.') || (e - p == 2 && *p == '.' && p[1] == '.')) { p = e; ch = 1; continue; }
    if (o - d > SN - 14) { *d = 0; return 1; }
    for (n = 0; p < e; p++) {
      if (p == x) { if (n) { *o++ = '.'; n = 8; } continue; }
      c = (u8)*p;
      if (c == ' ' || c == '.' || (c & 0xC0) == 0x80) { ch = 1; continue; }
      if (c > 127 || c < 32 || strchr("\"*+,:;<=>?[]|", c)) { c = '_'; ch = 1; }
      if (n == 8 && (!x || p < x)) { ch = 1; continue; }
      if (n == 11) { ch = 1; break; }
      *o++ = lo(c); n++;
    }
    if (o > d && o[-1] == '.') o--;
    p = e;
    if (*p) *o++ = '/';
  }
  *o = 0;
  return ch;
}
static u16 hn, hc, *hs;                 /* the names so far, only 16 bits of each */
static u8 seen(cc *p) {                 /* is there such a name already? */
  u16 h = 0, i, *t;
  for (; *p; p++) h = h * 31 + (u8)*p;
  for (i = 0; i < hn; i++) if (hs[i] == h) return 1;
  if (hn == hc) { if (heap_free() < 2500) return 0; hc += 64; t = xm(hc * 2); if (hs) memcpy(t, hs, hn * 2); xf(hs); hs = t; }
  hs[hn++] = h;
  return 0;
}
void BANKED(uniq0)(void) { hs = 0; hn = hc = 0; }
void BANKED(uniq1)(void) { xf(hs); hs = 0; }
void BANKED(uniq_)(char *n) {
  char *p, *q, x[5]; u8 i;
  if (!seen(n)) return;
  for (q = p = n; *p; p++) if (*p == '/') q = p + 1;
  for (p = q; *p && *p != '.'; p++) ;
  strcpy(x, p);
  if (p - q > 6) p = q + 6;
  for (i = '2'; i <= '9'; i++) { p[0] = '~'; p[1] = i; strcpy(p + 2, x); if (!seen(n)) break; }
}
