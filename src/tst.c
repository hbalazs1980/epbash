#include "sh.h"
/* two rare tests of [ and [[ (regex.c): -v, and -nt -ot -ef */
u8 BANKED(t_isset)(char *s) {
  Var *v; u8 r;
    char *b = strchr(s, '['), *t; i16 ix;
    if (!b) { v = var_find(s); return v && (v->val || (v->el && (v->fl & VF_ASSOC ? var_get(s) != 0 : arr_get(v, 0) != 0))); }
    *b = 0; v = var_find(s); *b++ = '['; t = sdup(b); if (*t) t[strlen(t) - 1] = 0;
    if (!v) { xf(t); return 0; }
    if (eq(t, "@") || eq(t, "*")) r = v->el != 0; else { ix = arr_ix(v, t); r = arr_get(v, ix) != 0; }
    xf(t); return r;
}
/* the whole path of a name, without . and .. : -ef compares these */
#ifdef HOST
#define LOW(c) (c)
#else
#define LOW(c) lo((u8)(c))
#endif
static char *whole(cc *p) {
  Sb b; char c[80]; cc *e; u16 k, r;
  fs_getcwd(c); sb_init(&b); r = c[1] == ':' ? 2 : 0;
  if (*p == '/') c[r] = 0;
  if (p[0] && p[1] == ':') { if (lo((u8)p[0]) != lo((u8)c[0])) { c[0] = lo((u8)p[0]); c[2] = 0; } p += 2; if (*p == '/') c[2] = 0; }
  k = strlen(c); while (k > r && c[k - 1] == '/') k--; sb_sn(&b, c, k);
  while (*p) {
    while (*p == '/') p++;
    for (e = p; *e && *e != '/'; e++) ;
    k = e - p;
    if (k == 2 && p[0] == '.' && p[1] == '.') { while (b.n > r && b.p[b.n - 1] != '/') b.n--; if (b.n > r) b.n--; }
    else if (k && !(k == 1 && *p == '.')) { sb_c(&b, '/'); for (; p < e; p++) sb_c(&b, LOW(*p)); }
    p = e;
  }
  return sb_done(&b);
}
u8 BANKED(t_newer)(u8 k, char *a, char *b) {
  Ent *e, *f; u8 r = 0;
  e = xm(sizeof(Ent)); f = xm(sizeof(Ent));
  if (k == 14) { char *t = a; a = b; b = t; }
  if (!fs_stat(a, e)) { if (fs_stat(b, f)) r = k != 15; else if (k == 15) { a = whole(a); b = whole(b); r = eq(a, b); xf(a); xf(b); } else r = e->date > f->date || (e->date == f->date && e->time > f->time); }
  xf(e); xf(f);
  return r;
}
