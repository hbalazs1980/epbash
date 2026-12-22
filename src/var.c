/* variables, arrays, scopes, positional parameters */
#include "sh.h"
Var *vars;
Args pos;
u8 scope_lvl;
static u8 sub_lvl;                      /* > 0: changes above this level are saved */
typedef struct Save { struct Save *next; u8 lvl; u8 mark, osub; char *name; Var *old; } Save;
static Save *saves;
static char sbuf[12];

Var *var_find(cc *name) {
  Var *v; char c = *name;
  for (v = vars; v; v = v->next) if (*v->name == c && eq(v->name, name)) return v;
  return 0;
}
static void el_free(Elem *e) { Elem *n; for (; e; e = n) { n = e->next; xf(e->v); xf(e); } }
void var_clear(Var *v) { xf(v->val); v->val = 0; el_free(v->el); v->el = 0; }
static void vfree(Var *v) { var_clear(v); xf(v->name); xf(v); }
static Var *vnew(cc *name) {
  Var *v = xkeep(xm(sizeof(Var)));
  memset(v, 0, sizeof(Var));
  v->name = kdup(name);
  return v;
}
static Var *detach(cc *name) {
  Var **q, *v;
  for (q = &vars; (v = *q) != 0; q = &v->next) if (eq(v->name, name)) { *q = v->next; return v; }
  return 0;
}
static Var *vcopy(Var *o) {
  Var *v = vnew(o->name); Elem *e, **q = &v->el, *n;
  v->fl = o->fl;
  if (o->val) v->val = kdup(o->val);
  for (e = o->el; e; e = e->next) {
    n = xkeep(xm(sizeof(Elem))); n->next = 0; n->i = e->i; n->v = kdup(e->v); *q = n; q = &n->next;
  }
  return v;
}
static Save *mksave(cc *name) {
  Save *s = xkeep(xm(sizeof(Save)));
  s->lvl = scope_lvl; s->mark = 0; s->old = 0; s->name = 0;
  if (name) s->name = kdup(name);
  s->next = saves; saves = s;
  return s;
}
void var_local(cc *name) {
  Save *s; Var *v;
  for (s = saves; s && !s->mark; s = s->next) if (eq(s->name, name)) return;
  s = mksave(name);
  s->old = detach(name);
  if (s->old && (s->old->fl & VF_X)) { v = vnew(name); v->fl = VF_X; v->next = vars; vars = v; }
}
/* in a subshell the first change of a variable saves the old one */
static void touch(cc *name) {
  Save *s; Var *v;
  if (!sub_lvl) return;
  for (s = saves; s && s->lvl >= sub_lvl; s = s->next) if (!s->mark && eq(s->name, name)) return;
  /* it belongs to the subshell level: behind the entries of inner functions */
  v = var_find(name);
  s = mksave(name);
  if (v) s->old = vcopy(v);
  s->lvl = sub_lvl;
  if (scope_lvl != sub_lvl) {           /* move it below the inner levels */
    Save **q;
    saves = s->next;
    for (q = &saves; *q && (*q)->lvl > sub_lvl; q = &(*q)->next) ;
    s->next = *q; *q = s;
  }
}
void scope_push(u8 sub) {
  Save *s;
  scope_lvl++;
  s = mksave(0); s->mark = 1; s->osub = sub_lvl;
  if (sub) sub_lvl = scope_lvl;
}
void scope_pop(void) {
  Save *s; Var *v;
  while (saves && saves->lvl >= scope_lvl) {
    s = saves; saves = s->next;
    if (s->mark) sub_lvl = s->osub;
    else {
      v = detach(s->name);
      if (v) vfree(v);
      if (s->old) { s->old->next = vars; vars = s->old; }
      xf(s->name);
    }
    xf(s);
  }
  if (scope_lvl) scope_lvl--;
}
Var *var_make(cc *name) {
  Var *v;
  touch(name);
  v = var_find(name);
  if (!v) { v = vnew(name); v->next = vars; vars = v; }
  return v;
}
void var_unset(cc *name) { Var *v; touch(name); v = detach(name); if (v) vfree(v); }
cc *arr_get(Var *v, i16 idx) {
  Elem *e;
  if (!(v->fl & VF_ARR)) return idx ? 0 : v->val;
  if (idx < 0) { i16 m = -1; for (e = v->el; e; e = e->next) m = e->i; idx += m + 1; }
  for (e = v->el; e; e = e->next) if (e->i == idx) return e->v;
  return 0;
}
cc *var_get(cc *name) {
  Var *v; u16 n;
  switch (*name) {
  case '?': ltoa10(status, sbuf); return sbuf;
  case '#': ltoa10(pos.n, sbuf); return sbuf;
  case '$': return "1";
  case '!': return "";
  case '-': n = 0; if (opt_e) sbuf[n++] = 'e'; if (interactive) sbuf[n++] = 'i'; if (opt_u) sbuf[n++] = 'u';
    if (opt_x) sbuf[n++] = 'x'; sbuf[n] = 0; return sbuf;
  case 'R':
    if (eq(name, "RANDOM")) {
      static u16 rnd = 0;
      if (!rnd) rnd = hal_ticks() ^ hal_exosvar(0, 39, 0) ^ 0x5A17;
      rnd ^= rnd << 7; rnd ^= rnd >> 9; rnd ^= rnd << 8;
      ltoa10(rnd & 0x7FFF, sbuf); return sbuf;
    }
    break;
  case 'S': if (eq(name, "SECONDS")) { ltoa10(hal_ticks(), sbuf); return sbuf; } break;
  case 'L': if (eq(name, "LINENO")) { ltoa10(src ? src->line : 0, sbuf); return sbuf; } break;
  }
  if (isdg(*name)) {
    n = (u16)atol_(name);
    if (!n) return pos.name;
    return n <= pos.n ? pos.v[n - 1] : 0;
  }
  v = var_find(name);
  return v ? arr_get(v, 0) : 0;
}
cc *vgets(cc *name) { cc *s = var_get(name); return s ? s : ""; }
static u8 ro(Var *v) {
  if (v->fl & VF_RO) { errs(v->name, 0, "readonly variable"); status = 1; if (interactive) sh_abort(1); flow = FL_EXIT; return 1; }
  return 0;
}
static char *vint(Var *v, cc *val) {
  char *t, *r = xm(12);
  if (v->fl & VF_INT) { t = sdup(val); ltoa10(arith(t), r); xf(t); return xkeep(r); }
  xf(r);
  return kdup(val);
}
void var_set(cc *name, cc *val) {
  Var *v = var_make(name); char *n;
  if (ro(v)) return;
  if (v->fl & VF_ARR) { var_seti(name, 0, val); return; }
  n = vint(v, val);
  xf(v->val); v->val = n;
}
void var_seti(cc *name, i16 idx, cc *val) {
  Var *v = var_make(name); Elem **q, *e; char *n;
  if (ro(v)) return;
  if (!(v->fl & VF_ARR)) {
    v->fl |= VF_ARR;
    if (v->val) { e = xkeep(xm(sizeof(Elem))); e->next = 0; e->i = 0; e->v = v->val; v->val = 0; v->el = e; }
  }
  if (idx < 0) { for (e = v->el; e; e = e->next) if (!e->next) { idx += e->i + 1; break; } }
  if (idx < 0) { errs(name, 0, "bad array subscript"); status = 1; return; }
  n = vint(v, val);
  for (q = &v->el; (e = *q) != 0 && e->i < idx; q = &e->next) ;
  if (e && e->i == idx) { xf(e->v); e->v = n; return; }
  e = xkeep(xm(sizeof(Elem))); e->i = idx; e->v = n; e->next = *q; *q = e;
}
i16 is_assign(cc *w) {
  cc *p = w; u16 d = 0;
  if (!isid(*p) || isdg(*p)) return 0;
  while (isid(*p)) p++;
  if (*p == '[') {
    cc *b = p;
    for (; *p; p++) { if (*p == '[') d++; else if (*p == ']' && !--d) { p++; break; } }
    if (*p == '=' || (*p == '+' && p[1] == '=')) return b - w;
    return 0;
  }
  if (*p == '=' || (*p == '+' && p[1] == '=')) return p - w;
  return 0;
}
/* the list of a=( ... ) */
static void arr_list(cc *name, cc *list, u8 app) {
  Src s; char *w, *t, *u; i16 idx = 0; Vec v; u16 i; Var *x; Elem *e; cc *p;
  x = var_make(name);
  if (ro(x)) return;
  /* expand first: the old values may be used */
  vec_init(&v);
  src_push(&s, SRC_STR, list, 0);
  while ((w = lex_word1()) != 0) {
    if (*w == '[' && (t = strchr(w, ']')) != 0 && t[1] == '=') {
      char *q; Sb b;
      *t = 0; q = expand1(w + 1, 0); u = expand1(t + 2, 0);
      sb_init(&b); sb_c(&b, 1); sb_n(&b, arith(q)); sb_c(&b, '='); sb_s(&b, u); xf(q); xf(u);
      vec_add(&v, sb_done(&b));
    } else expand(w, X_FULL, &v);
    xf(w);
  }
  src_pop();
  x = var_make(name);
  if (!app) var_clear(x);
  x->fl |= VF_ARR;
  if (x->val) { t = sdup(x->val); xf(x->val); x->val = 0; x->fl &= ~VF_ARR; x->val = kdup(t); xf(t); var_seti(name, 0, x->val); }
  for (e = x->el; e; e = e->next) idx = e->i + 1;
  for (i = 0; i < v.n; i++) {
    p = v.v[i];
    if (*p == 1) { idx = (i16)atol_(p + 1); p = strchr(p, '=') + 1; }
    var_seti(name, idx++, p);
  }
  vec_free(&v);
}
static void assign(cc *name, u8 app, cc *val) {
  char *br, *n = sdup(name), *k; cc *old; Sb b; Var *v; i16 idx = 0; char *t = 0; u8 arr = 0;
  br = strchr(n, '[');
  if (br) {
    *br++ = 0; br[strlen(br) - 1] = 0; arr = 1;
    k = expand1(br, 0); idx = (i16)arith(k); xf(k);
  }
  v = var_find(n);
  if (app) {
    old = v ? arr_get(v, idx) : 0;
    if (!old) old = "";
    if (v && (v->fl & VF_INT)) { sb_init(&b); sb_n(&b, atol_(old) + arith((char *)val)); }
    else { sb_init(&b); sb_s(&b, old); sb_s(&b, val); }
    val = t = sb_done(&b);
  }
  if (arr) var_seti(n, idx, val); else var_set(n, val);
  xf(t); xf(n);
}
/* a raw word (quotes and $ inside) */
void do_assign(cc *raw) {
  i16 n = is_assign(raw); char *name, *val; cc *p; u8 app = 0; u16 l;
  l = n; while (raw[l] != '=') l++;
  p = raw + l + 1;
  if (raw[l - 1] == '+') { app = 1; l--; }
  name = xm(l + 1); memcpy(name, raw, l); name[l] = 0;
  if (*p == '(' && p[l = strlen(p) - 1] == ')') {
    val = sdup(p + 1); val[l - 1] = 0;
    arr_list(name, val, app);
  } else {
    val = expand1(p, 0);
    assign(name, app, val);
  }
  xf(val); xf(name);
}
/* name=value, the value is ready */
void assign_text(cc *w) {
  char *t = sdup(w), *p = strchr(t, '='); u8 app = 0;
  *p = 0;
  if (p[-1] == '+') { p[-1] = 0; app = 1; }
  assign(t, app, p + 1);
  xf(t);
}
void pos_free(void) {
  u16 i;
  if (!pos.own) return;
  for (i = 0; i < pos.n; i++) xf(pos.v[i]);
  xf(pos.v);
}
