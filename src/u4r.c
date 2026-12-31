/* paste */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#include "inp.h"
B(c_paste) {
  Str *s[8]; u8 k = 0, j, any, ser = 0; char *l, *d = "\t"; i16 i = 1; Vec o; u16 q; i16 r = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    char *p = v[i] + 1;
    if (*p == 's') { ser = 1; p++; }
    if (*p == 'd') d = optarg_(v, n, &i, p); else if (*p) return usage(v, "[-s] [-d char] file ...");
  }
  if (i >= n) { n = 1; i = 0; }         /* the input */
  for (; i < n && k < 8; i++) { if (!i || eq(v[i], "-")) { s[k++] = fd[0]; if (!fd[0]) return 1; if (fd[0] != con) fd[0]->refs++; } else { s[k] = str_open(v[i], 0); if (!s[k]) { errfs("paste", v[i]); r = 1; goto out; } k++; } }
  if (ser) for (j = 0; j < k; j++) { for (any = 0; (l = sgets_(s[j])) != 0; any = 1) { if (any && *d) outc(*d); outs(l); xf(l); } nl(); }
  else for (;;) {
    vec_init(&o); any = 0;
    for (j = 0; j < k; j++) { l = sgets_(s[j]); if (l) any = 1; vec_add(&o, l ? l : sdup("")); }
    if (any) { for (q = 0; q < o.n; q++) { if (q && *d) outc(*d); outs(o.v[q]); } nl(); }
    vec_free(&o);
    if (!any) break;
  }
out:
  for (j = 0; j < k; j++) str_close(s[j]);
  return r;
}
