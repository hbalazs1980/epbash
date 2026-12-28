/* assignments */
#include "sh.h"
/* the place of the element [t]. An associative array counts its elements in the order they were made; a new key waits in arr_key */
i16 BANKED(arr_ix)(Var *v, char *t) {
  Elem *e; i16 m = 0;
  if (!v || !(v->fl & VF_ASSOC)) return (i16)arith(t);
  for (e = v->el; e; e = e->next) { if (e->k && eq(e->k, t)) return e->i; m = e->i + 1; }
  xf(arr_key); arr_key = kdup(t);
  return m;
}
/* the list of a=( ... ) */
static void arr_list(cc *name, cc *list, u8 app) {
  Src s; char *w, *t, *u; i16 idx = 0; Vec v; u16 i; Var *x; Elem *e; cc *p;
  x = var_make(name);
  if (var_ro(x)) return;
  /* expand first: the old values may be used */
  vec_init(&v);
  src_push(&s, SRC_STR, list, 0);
  while ((w = lex_word1()) != 0) {
    if (*w == '[' && (t = strchr(w, ']')) != 0 && (t[1] == '=' || (t = strstr(w, "]=")) != 0)) {
      char *q; Sb b;
      *t = 0; q = expand1(w + 1, 0); u = expand1(t + 2, 0);
      sb_init(&b); sb_c(&b, 1); if (x->fl & VF_ASSOC) sb_s(&b, q); else sb_n(&b, arith(q)); sb_c(&b, 2); sb_s(&b, u); xf(q); xf(u);
      vec_add(&v, sb_done(&b));
    } else expand(w, X_FULL, &v);
    xf(w);
  }
  src_pop();
  x = var_make(name);
  if (!app) var_clear(x);
  x->fl |= VF_ARR;
  if ((t = x->val) != 0) { x->val = 0; var_seti(name, 0, t); xf(t); }
  for (e = x->el; e; e = e->next) idx = e->i + 1;
  for (i = 0; i < v.n; i++) {
    p = v.v[i];
    if (x->fl & VF_ASSOC) {             /* [key]=value, or key value key value */
      char *k = v.v[i];
      if (*k == 1) { k++; t = strchr(k, 2); *t++ = 0; p = t; } else p = i + 1 < v.n ? v.v[++i] : "";
      var_seti(name, arr_ix(x, k), p); continue;
    }
    if (*p == 1) { idx = (i16)atol_(p + 1); p = strchr(p, 2) + 1; }
    var_seti(name, idx++, p);
  }
  vec_free(&v);
}
/* takes over val: the variable gets it as it is (a long text would not fit twice) */
static void assign(cc *name, u8 app, char *val) {
  char *br, *n = sdup(name), *k; cc *old; Sb b; Var *v; i16 idx = 0; u8 arr = 0;
  br = strchr(n, '[');
  if (br) {
    *br++ = 0; br[strlen(br) - 1] = 0; arr = 1;
    v = var_find(n); k = expand1(br, 0); idx = arr_ix(v, k); xf(k);
  }
  v = arr ? var_find(n) : var_make(n);
  if (!arr && !(v->fl & (VF_ARR | VF_INT | VF_RO | VF_UP | VF_LOW))) {
    if (app && v->val) {                /* += grows it in its place */
      b.p = v->val; b.n = b.cap = strlen(b.p);
      sb_s(&b, val); v->val = xkeep(sb_done(&b));
    } else { xf(v->val); v->val = xkeep(val); val = 0; }
  } else {
    if (app) {
      old = v ? arr_get(v, idx) : 0;
      if (!old) old = "";
      sb_init(&b);
      if (v && (v->fl & VF_INT)) sb_n(&b, atol_(old) + arith(val));
      else { sb_s(&b, old); sb_s(&b, val); }
      xf(val); val = sb_done(&b);
    }
    if (arr) var_seti(n, idx, val); else var_set(n, val);
  }
  xf(val); xf(n);
}
/* a raw word (quotes and $ inside) */
void BANKED(do_assign)(cc *raw) {
  i16 n = is_assign(raw); char *name, *val; cc *p; u8 app = 0; u16 l;
  l = n; while (raw[l] != '=') l++;
  p = raw + l + 1;
  if (raw[l - 1] == '+') { app = 1; l--; }
  name = xm(l + 1); memcpy(name, raw, l); name[l] = 0;
  if (*p == '(' && p[l = strlen(p) - 1] == ')') {
    val = sdup(p + 1); val[l - 1] = 0;
    arr_list(name, val, app); xf(val);
  } else assign(name, app, expand1(p, 0));
  xf(name);
}
/* name=value, the value is ready */
void BANKED(assign_text)(cc *w) {
  char *t = sdup(w), *p = strchr(t, '='); u8 app = 0;
  *p = 0;
  if (p[-1] == '+') { p[-1] = 0; app = 1; }
  assign(t, app, sdup(p + 1));
  xf(t);
}
char *BANKED(caseconv)(cc *v, u8 m) {    /* 1 ^  2 ^^  3 ,  4 ,, */
  char *t = sdup(v), *p;
  for (p = t; *p; p++) { *p = m < 3 ? up(*p) : lo(*p); if (m & 1) break; }
  return t;
}

