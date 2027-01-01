/* the rarely used half of the functions (parse.c has fn_def), and :command */
#include "sh.h"
/* ---- functions and aliases. What a subshell does to them ends with it: its own ones go, those of the outside that it dropped come back */
static void fdel(Func *f) {             /* it is off the list; freed when idle */
  f->dead = 1; if (f->refs) return;
  if (f->al) xf(f->body); else node_free(f->body);
  xf(f->name); xf(f);
}
static void foff(Func *f) { Func **q = f->al ? &aliases : &funcs; for (; *q; q = &(*q)->next) if (*q == f) { *q = f->next; break; } }
static Save *smark(void) { Save *s = saves; while (!s->mark || s->lvl != sub_lvl) s = s->next; s->mark |= 2; return s; }
void BANKED(fn_new)(Func *f) { f->lvl = sub_lvl; smark(); }
void BANKED(fn_off)(Func *f) {
  foff(f);
  if (f->lvl < sub_lvl) { Save *s = smark(); f->next = (Func *)s->old; s->old = (Var *)f; }
  else fdel(f);
}
void BANKED(fn_back)(Save *s) {
  Func *f, *g; u8 k;
  for (k = 0; k < 2; k++) for (f = k ? aliases : funcs; f; f = g) { g = f->next; if (f->lvl >= s->lvl) { foff(f); fdel(f); } }
  for (f = (Func *)s->old; f; f = g) { g = f->next; if (f->al) { f->next = aliases; aliases = f; } else { f->next = funcs; funcs = f; } }
}

/* :command = an EXOS / EXDOS command */
i16 BANKED(exos_cmd)(char **v, u16 n) {
  Sb s; u16 i; char *p;
  sb_init(&s); sb_s(&s, v[0] + 1);
  for (i = 1; i < n; i++) { sb_c(&s, ' '); sb_s(&s, v[i]); }
  p = sb_done(&s); con_flush();
  scr_sync(1); status = hal_ext(p); scr_sync(2);
  if (status) errs(p, 0, "not understood");
  xf(p);
  return status;
}
