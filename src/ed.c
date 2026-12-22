#include "sh.h"
#ifndef HOST
char *BANKED(readline_)(cc *p, u8 fl) {
  Sb b; i16 c; (void)fl;
  if (p) outs(p); con_flush(); sb_init(&b);
  for (;;) { c = con_key(); if (c == 13) break; if (c == 8) c = 0xA4; if (c == 0xA4) { if (b.n) { b.n--; sputc(con, 8); sputc(con, ' '); sputc(con, 8); con_flush(); } continue; } if (c == 4) return 0; sputc(con, (char)c); con_flush(); sb_c(&b, (char)c); }
  sputc(con, '\n'); return sb_done(&b);
}
void BANKED(hist_init)(void) {} void BANKED(hist_add)(cc *s) { (void)s; } void BANKED(hist_save)(void) {}
i16 BANKED(c_history)(i16 n, char **v) { (void)n; (void)v; return 0; }
#endif
