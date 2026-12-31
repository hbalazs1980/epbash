/* the words of expr: length, index, substr (0: none of them, ei as it was) */
#include "sh.h"
extern char **ev; extern i16 en, ei;
static u8 is(cc *s) { return eq(ev[ei], s); }
static char *ret(i32 v) { char *t = xm(12); ltoa10(v, t); return t; }
/* a plain word is taken here: at 128 KB every call into another bank loads it */
static char *arg(void) { return ei < en && !strchr("(lis", ev[ei][0]) ? sdup(ev[ei++]) : ex_prim(); }
char *BANKED(ex_word)(void) {
  char *r, *a, *b;
  if (is("length") && ei + 1 < en) { ei++; a = arg(); r = ret(strlen(a)); xf(a); return r; }
  if (is("index") && ei + 2 < en) {
    u16 i; ei++; a = arg(); b = arg(); for (i = 0; a[i] && !strchr(b, a[i]); i++) ;
    r = ret(a[i] ? i + 1 : 0); xf(a); xf(b); return r;
  }
  if (is("substr") && ei + 3 < en) {
    i32 p, k; char *q; u16 l; ei++; a = arg(); b = arg(); p = atol_(b); xf(b); b = arg(); k = atol_(b); xf(b);
    l = strlen(a); if (p < 1 || p > l || k < 1) { *a = 0; return a; }
    if (k > l - p + 1) k = l - p + 1; q = xm((u16)k + 1); memcpy(q, a + (u16)p - 1, (u16)k); q[(u16)k] = 0; xf(a); return q;
  }
  return 0;
}
