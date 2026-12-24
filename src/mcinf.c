/* mc: what the information panel shows (C-x i) */
#include "sh.h"
#ifndef HOST
#include "mc.h"
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
static void nv(Sb *b, cc *n, cc *v) { sb_s(b, n); sb_c(b, '\n'); sb_s(b, *v ? v : "-"); sb_c(b, '\n'); }
static void nn(Sb *b, cc *n, u32 v, cc *u) { char t[40]; ltoa10(v, t); strcat(t, u); nv(b, n, t); }
char *BANKED(mc_inf)(void) {            /* the information panel (C-x i): lines for qv.c, a name (with a space before it) and its value, or "-" */
  Pane *p = pn + act; Sb b, d; u32 x, y; u8 i; char t[4]; static cc *const n[] = { "read only ", "hidden ", "system ", 0, "directory ", "archive " };
  get(p, p->cur, &f1); sb_init(&b); sb_s(&b, "-\n"); nv(&b, " File", f1.e.name); if (f1.e.attr & A_DIR && !f1.e.size) nv(&b, " Size", "a directory"); else nn(&b, " Size", f1.e.size, " bytes");
  sb_init(&d); if (f1.e.date) { char *q = sdup("%Y-%m-%d %H:%M"); date_text(q, &d, f1.e.time, f1.e.date); xf(q); } { char *q = sb_done(&d); nv(&b, " Modified", q); xf(q); }
  sb_init(&d); for (i = 0; i < 6; i++) if (n[i] && f1.e.attr & 1 << i) sb_s(&d, n[i]); { char *q = sb_done(&d); nv(&b, " Attribs", q); xf(q); }
  sb_s(&b, "-\n"); nv(&b, " Directory", p->path); nn(&b, " Files", p->n, "");
  t[0] = up((u8)p->path[0]); t[1] = ':'; t[2] = 0;
  if (!fs_df(t[0] - '@', &x, &y)) { x >>= 10; y >>= 10; sb_s(&b, "-\n"); nv(&b, " Drive", t); nn(&b, " Total", x, " KB"); nn(&b, " Free", y, " KB"); }
  sb_s(&b, "-\n"); nn(&b, " Memory", heap_free(), " bytes free");
  return sb_done(&b);
}
#endif
