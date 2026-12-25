/* awk: the interpreter. Numbers are decimal: 9-10 digits and an exponent, whole numbers are exact to 2^31 */
#define AWK_1
#include "awk.h"
u8 awk_on;                              /* it runs (one at a time) */
static jmp_buf jb;
#ifdef HOST
static u16 bsp;
#else
extern u16 bsp;                         /* the stack of the banks (crt.s) */
#endif
static u16 bsp0;
static Val *frame, rv; static N *rng; static i16 xst;  /* the locals, the value of return; the exit status */
char *rec; static char **fld; static u16 nf, fcap; static u8 split_, dirty;     /* $0 and the fields */
static Str *in; static char **args; static i16 nargs, argi; static u8 used, nostd;
i32 nr, seed, oseed; static i32 fnr;
Sym *s_fs, *s_cfmt, *s_rst, *s_rl; static Sym *s_rs, *s_nr, *s_fnr, *s_ofs, *s_ors, *s_sub, *s_ofmt, *s_fn;
typedef struct Out { struct Out *next; Str *s; u8 k; char name[]; } Out;        /* open files: 1 > 2 >> 3 | 4 < 5 cmd | */
static Out *outs_;
static i16 run(N *n);
static u8 erel(N *n);
void BANKED(ak_die)(void) { longjmp(jb, 1); }
static void aerr(cc *m, cc *w) { errs("awk", m, w); ak_die(); }
static void setn(Val *v, i32 n) { v->t = T_NUM; v->n.m = n; v->n.e = 0; }
static void sets(Val *v, char *s) { v->t = T_STR; v->s = s; }           /* takes s */
static char *str(Val *v) { return str_(v, s_cfmt); }
static void evs(N *n, Val *v) { eval(n, v); str(v); }
static char *cstr(char *a, u16 n) { char *t = xm(n + 1); memcpy(t, a, n); t[n] = 0; return t; }

/* ---- values --------------------------------------------------------- */
static void afree(Arr *a) { Ent_ *e, *d; if (!a) return; for (e = a->first; e; e = d) { d = e->d; if (e->v.t >= T_STR) xf(e->v.s); xf(e); } xf(a); }
void BANKED(ak_vfree)(Val *v) { if (v->t == T_ARR) afree((Arr *)v->s); else if (v->t == T_STR || v->t == T_IN) xf(v->s); v->t = T_UN; }
static void vcopy_(Val *d, Val *s) { *d = *s; if (s->t == T_STR || s->t == T_IN) d->s = sdup(s->s); else if (s->t == T_REF) d->t = T_UN; else if (s->t == T_ARR) aerr("an array where a value is needed", 0); }
/* values */
static void num(Val *v, Num *r) { if (v->t == T_NUM) *r = v->n; else if (v->t == T_STR || v->t == T_IN) looks(v->s, r); else r->m = r->e = 0; }
static u8 truth(N *n) {
  Val v; Num t; u8 r = 0;
  switch (n->op) {
  case O_OR: return truth(n->a) || truth(n->b);
  case O_AND: return truth(n->a) && truth(n->b);
  case O_NOT: return !truth(n->a);
  case O_REL: return erel(n);
  }
  eval(n, &v);
  if (v.t == T_NUM) return v.n.m != 0;
  if (v.t == T_STR) r = *v.s != 0;
  else if (v.t == T_IN) r = looks(v.s, &t) ? t.m != 0 : *v.s != 0;
  vfree(&v); return r;
}
static void evn(N *n, Num *r) { Val v; eval(n, &v); num(&v, r); vfree(&v); }
static i32 evi(N *n) { Val v; eval(n, &v); return toi(&v); }
/* ---- arrays */
static u8 hash(cc *s) { u8 h = 0; while (*s) h = h * 5 + *s++; return (h ^ h >> 4) & 15; }
Ent_ *BANKED(ak_afind)(Arr *a, cc *k, u8 make) {
  u8 h = hash(k); Ent_ *e;
  for (e = a->b[h]; e; e = e->h) if (eq(e->k, k)) return e;
  if (!make) return 0;
  e = xm(sizeof(Ent_) + strlen(k) + 1); strcpy(e->k, k); e->v.t = T_UN; e->dead = 0;
  e->h = a->b[h]; a->b[h] = e; e->d = 0;
  if (a->last) a->last->d = e; else a->first = e;
  a->last = e;
  return e;
}
static void apurge(Arr *a) {
  Ent_ *e, **q = &a->first, *l = 0;
  while ((e = *q) != 0) if (e->dead) { *q = e->d; xf(e); } else { l = e; q = &e->d; }
  a->last = l; a->dead = 0;
}
static void akill(Arr *a, Ent_ *e) { vfree(&e->v); e->dead = 1; a->dead = 1; }
static void adel(Arr *a, cc *k) {
  Ent_ **q, *e;
  for (q = &a->b[hash(k)]; (e = *q) != 0; q = &e->h) if (eq(e->k, k)) { *q = e->h; akill(a, e); if (!a->loop) apurge(a); return; }
}
void BANKED(ak_aclear)(Arr *a) { Ent_ *e; memset(a->b, 0, sizeof(a->b)); for (e = a->first; e; e = e->d) if (!e->dead) akill(a, e); if (!a->loop) apurge(a); }
Val *BANKED(ak_cell)(N *n) { return n->op == O_LOC ? frame + n->x : &((Sym *)n->a)->v; }
Arr *BANKED(ak_arr)(N *n) {
  Val *v = cell(n); Arr *a;
  while (v->t == T_REF) v = (Val *)v->s;
  if (v->t == T_ARR) return (Arr *)v->s;
  if (v->t != T_UN) aerr("not an array", n->op == O_VAR ? ((Sym *)n->a)->name : 0);
  a = xm(sizeof(Arr)); memset(a, 0, sizeof(Arr)); v->t = T_ARR; v->s = (char *)a;
  return a;
}
static char *key(N *l) {                /* the subscripts as one text */
  Val v; Sb b;
  evs(l, &v); if (!l->d) return v.s;
  sb_init(&b);
  for (;;) { sb_s(&b, v.s); xf(v.s); if (!(l = l->d)) break; sb_s(&b, symstr(s_sub)); evs(l, &v); }
  return sb_done(&b);
}
/* ---- the record */
static u8 plainre(cc *p) { for (; *p; p++) if (strchr("\\^$.[]|()*+?{}", *p)) return 0; return 1; }
u8 BANKED(ak_find)(cc *pat, cc *s, u16 from) {      /* re_so[0], re_eo[0] */
  if (*pat && plainre(pat)) {
    cc *q = strstr(s + from, pat);
    if (!q) return 0;
    re_so[0] = q - s; re_eo[0] = re_so[0] + strlen(pat); return 1;
  }
  return re_search(pat, s, from, from ? 5 : 1);
}
static Arr *sparr; u16 ak_spn;
static void addf(char *p, u16 n) {      /* the next field, or element of sparr */
  char *t = cstr(p, n);
  if (sparr) { char k[12]; Ent_ *e; ltoa10(++ak_spn, k); e = afind(sparr, k, 1); e->v.s = t; e->v.t = T_IN; return; }
  if (nf >= fcap) { char **z; fcap += 16; z = xm(fcap * sizeof(char *)); if (nf) memcpy(z, fld, nf * sizeof(char *)); xf(fld); fld = z; }
  fld[nf++] = t;
}
static void clrf(void) { while (nf) xf(fld[--nf]); }
#define WS(c) ((c) == ' ' || (u8)((c) - 9) < 2 || (c) == '\r')
void BANKED(ak_pieces)(char *s, cc *fs, Arr *a) {
  char *q; u16 at;
  sparr = a; ak_spn = 0;
  if (fs[0] == ' ' && !fs[1]) {
    for (;;) { while (WS(*s)) s++; if (!*s) return; for (q = s; *q && !WS(*q); q++) ; addf(s, q - s); s = q; }
  }
  if (!*s) return;
  if (!*fs) { for (; *s; s++) addf(s, 1); return; }
  if (!fs[1] && fs[0] != ' ') { while ((q = strchr(s, *fs)) != 0) { addf(s, q - s); s = q + 1; } addf(s, strlen(s)); return; }
  for (at = 0; s[at] && find(fs, s, at); ) {
    if (re_eo[0] == re_so[0]) { at = re_so[0] + 1; continue; }
    addf(s, re_so[0]); s += re_eo[0]; at = 0;
  }
  addf(s, strlen(s));
}
/* the first n fields at least. split_: 0 not yet, 1 all of them, 2 as many as were asked for (most programs need one or two); srest: the rest of rec, sfs: FS */
static char *srest; static char sfs;
static void fsplit_(u16 n) {
  char *s, *q;
  if (split_ == 1) return;
  if (!split_) {
    clrf(); srest = rec; s = symstr(s_fs); sfs = *s; split_ = 1;
    if (sfs && !s[1] && (sfs == ' ' || *symstr(s_rs))) split_ = *rec ? 2 : 1;
  }
  if (split_ == 2) {
    sparr = 0;
    for (s = srest; nf < n; s = q) {
      if (sfs == ' ') { while (WS(*s)) s++; if (!*s) { split_ = 1; return; } for (q = s; *q && !WS(*q); q++) ; addf(s, q - s); }
      else { for (q = s; *q && *q != sfs; q++) ; addf(s, q - s); if (!*q) { split_ = 1; return; } q++; }
    }
    srest = s; return;
  }
  if (!*rec) return;
  { char *fs = symstr(s_fs); u8 rs = !*symstr(s_rs) && !(fs[0] == ' ' && !fs[1]);
    if (rs) { char *t = xm(strlen(fs) + 6); strcpy(t, "\n|"); if (!fs[1] && !plainre(fs)) strcat(t, "\\"); strcat(t, fs); pieces(rec, t, 0); xf(t); }
    else pieces(rec, fs, 0); }
}
static void fsplit(void) { fsplit_(0xFFFF); }
static void setrec(char *s) { xf(rec); rec = s; split_ = dirty = 0; }   /* takes s */
void BANKED(ak_join)(void) {
  Sb b; u16 i; char *o;
  if (!dirty) return;
  sb_init(&b); o = symstr(s_ofs);
  for (i = 0; i < nf; i++) { if (i) sb_s(&b, o); sb_s(&b, fld[i]); }
  xf(rec); rec = sb_done(&b); dirty = 0;
}
static void setnf(u16 n) {
  fsplit(); if (n > 2000) aerr("NF", "too big");
  while (nf > n) xf(fld[--nf]);
  sparr = 0; while (nf < n) addf(rec, 0);
  dirty = 1;
}
static void setfld(i32 k, char *s) {    /* takes s */
  if (k < 0 || k > 2000) aerr("bad field number", 0);
  if (!k) { setrec(s); return; }
  fsplit(); if (k > (i32)nf) setnf((u16)k);
  xf(fld[(u16)k - 1]); fld[(u16)k - 1] = s; dirty = 1;
}
/* v goes into the variable, element or field n (v stays) */
void BANKED(ak_store)(N *n, Val *v) {
  Val t, *c;
  if (n->op == O_FLD) { i32 k = evi(n->a); vcopy_(&t, v); str(&t); setfld(k, t.s); return; }
  if (n->op == O_IDX) { char *k = key(n->b); c = &afind(arr(n->a), k, 1)->v; xf(k); }
  else { c = cell(n); if (c->t == T_ARR) aerr("an array where a value is needed", 0); }
  vcopy_(&t, v); if (c->t != T_REF) vfree(c); *c = t;
  if (n->x && n->op == O_VAR) { vcopy_(&t, v); setnf((u16)toi(&t)); }
  else if (n->op == O_VAR) { if ((Sym *)n->a == s_nr) { vcopy_(&t, v); nr = toi(&t); } else if ((Sym *)n->a == s_fnr) { vcopy_(&t, v); fnr = toi(&t); } }
}
/* ---- input and output */
static char *readrec(Str *s) {          /* the next record or 0 */
  char *rs = symstr(s_rs); Sb b; i16 c; u8 bl = !*rs; char e = bl ? '\n' : *rs;
  chkint();
  if (*rs == '\n') return sgets_(s);
  while ((c = sgetc(s)) >= 0 && bl && (c == '\n' || c == '\r')) ;
  if (c < 0) return 0;
  sb_init(&b);
  for (; c >= 0; c = sgetc(s)) {
    if (c == '\r') continue;
    if (c == e) { if (!bl) break; c = sgetc(s); if (c == '\r') c = sgetc(s); if (c < 0 || c == '\n') break; sb_c(&b, '\n'); }
    sb_c(&b, (char)c);
  }
  if (bl && c < 0 && b.n && b.p[b.n - 1] == '\n') b.n--;
  return sb_done(&b);
}
static u8 cmdarg(cc *a) {               /* name=value */
  cc *q = a; Val v; Sym *s; char *t;
  if (isdg((u8)*q)) return 0;
  while (isid((u8)*q)) q++;
  if (*q != '=' || q == a) return 0;
  t = cstr((char *)a, q - a); s = ak_sym(t); xf(t);
  vfree(&s->v); v.s = esc_text(q + 1, 1); v.t = T_IN; s->v = v;
  if (s == ak_nf) s->v.t = T_IN;
  return 1;
}
static char *nextrec(void) {            /* of the files of the command line */
  char *l;
  for (;;) {
    if (!in) {
      if (nostd) return 0;
      while (argi < nargs && (!*args[argi] || cmdarg(args[argi]))) argi++;
      if (argi >= nargs) { nostd = 1; if (used) return 0; in = fd[0]; if (in) in->refs++; }
      else {
        cc *f = args[argi++]; used = 1;
        if (f[0] == '-' && !f[1]) { in = fd[0]; if (in) in->refs++; } else in = str_open(f, 0);
        if (!in) { errfs("awk", f); xst = 2; continue; }
        vfree(&s_fn->v); sets(&s_fn->v, sdup(f));
      }
      if (!in) return 0;
      fnr = 0;
    }
    l = readrec(in);
    if (l) { nr++; fnr++; return l; }
    str_close(in); in = 0;
  }
}
static void nrs(void) { vfree(&s_nr->v); setn(&s_nr->v, nr); vfree(&s_fnr->v); setn(&s_fnr->v, fnr); }
i16 BANKED(ak_oclose)(cc *name) {           /* 0: all */
  Out **q = &outs_, *o; i16 r = -1;
  while ((o = *q) != 0) {
    if (name && !eq(o->name, name)) { q = &o->next; continue; }
    *q = o->next; r = 0;
    if (o->k == 3) {                    /* the text goes to the command */
      Str *z = fd[0];
      str_rewind(o->s); fd[0] = o->s;
      r = run_string(o->name); flow = 0;
      fd[0] = z;
    }
    str_close(o->s); xf(o);
  }
  return r;
}
static Str *file(char *name, u8 k) {
  Out *o; Str *s = 0;
  for (o = outs_; o; o = o->next) if (eq(o->name, name) && (o->k < 3 ? k < 3 : o->k == k)) return o->s;
  if (k == 3) s = str_mem();
  else if (k == 5) { char *t = cmdsub(name); s = str_mem(); sputn(s, t, strlen(t)); if (*t) sputc(s, '\n'); xf(t); str_rewind(s); }
  else {
    i8 f = eq(name, "/dev/stdout") || (k < 3 && eq(name, "-")) ? 1 : eq(name, "/dev/stderr") ? 2 : eq(name, "/dev/stdin") || eq(name, "-") ? 0 : -1;
    if (f >= 0) { s = fd[f]; if (s) s->refs++; } else s = str_open(name, k == 4 ? 0 : k);
    if (!s) { if (k == 4) return 0; errfs("awk", name); longjmp(jb, 1); }
  }
  o = xm(sizeof(Out) + strlen(name) + 1); strcpy(o->name, name); o->s = s; o->k = k; o->next = outs_; outs_ = o;
  return s;
}
static void call(N *n, Val *r) {
  Fun *f = (Fun *)n->a; Val *fr_, *old = frame, *c; N *a; u8 i;
#ifndef HOST
  { u8 here; if ((u16)&here < 0xF280u) aerr("too many nested calls", 0); }
#endif
  fr_ = xm((f->n + 1) * sizeof(Val)); memset(fr_, 0, (f->n + 1) * sizeof(Val));
  for (a = n->b, i = 0; a; a = a->d, i++) {
    if (i >= f->n) aerr(f->name, "too many arguments");
    if (a->op == O_VAR || a->op == O_LOC) {     /* an array goes by reference */
      c = cell(a); while (c->t == T_REF) c = (Val *)c->s;
      if (c->t == T_ARR || (c->t == T_UN && !a->x)) { fr_[i].t = T_REF; fr_[i].s = (char *)c; continue; }
    }
    eval(a, fr_ + i);
  }
  frame = fr_; rv.t = T_UN;
  run(f->body->a);
  *r = rv; rv.t = T_UN;
  for (i = 0; i < f->n; i++) vfree(fr_ + i);
  frame = old; xf(fr_);
}
static u8 matches(N *re, char *s) { Val v; u8 r; if (re->op == O_RE) return find((char *)re->a, s, 0); evs(re, &v); r = find(v.s, s, 0); xf(v.s); return r; }
/* ---- expressions: r is a value of its own. Small functions with small frames: the stack is short */
#define SMALL(n) (!(n).e && (n).m < 1000000000L && (n).m > -1000000000L)
static void ar(u8 op, Num *a, Num *b) {
  if ((op == '+' || op == '-') && SMALL(*a) && SMALL(*b)) { if (op == '+') a->m += b->m; else a->m -= b->m; return; }
  arith_(op, a, b);
}
static void ebin(N *n, Val *r) { Num x; evn(n->a, &r->n); evn(n->b, &x); ar(n->x, &r->n, &x); r->t = T_NUM; }
static void easg(N *n, Val *r) {
  Num x;
  eval(n->b, r);
  if (n->x) { num(r, &x); vfree(r); evn(n->a, &r->n); r->t = T_NUM; ar(n->x, &r->n, &x); }
  store(n->a, r);
}
static void einc(N *n, Val *r) {
  Num y, o;
  evn(n->a, &r->n); y = r->n; o.e = 0; o.m = 1; ar(n->x ? '+' : '-', &r->n, &o);
  r->t = T_NUM; store(n->a, r); if (n->op == O_POST) r->n = y;
}
static u8 erel(N *n) {
  Val a, b; i8 c;
  eval(n->a, &a); eval(n->b, &b);
  if (a.t == T_NUM && b.t == T_NUM && a.n.e == b.n.e) c = a.n.m < b.n.m ? -1 : a.n.m != b.n.m;
  else { c = cmp(&a, &b); vfree(&a); vfree(&b); }
  switch (n->x) { case C_LT: return c < 0; case C_LE: return c <= 0; case C_EQ: return !c; case C_NE: return c != 0; case C_GT: return c > 0; }
  return c >= 0;
}
static void ecat(N *n, Val *r) {
  Val w; u16 a; char *s;
  evs(n->a, r); evs(n->b, &w); a = strlen(r->s);
  s = xm(a + strlen(w.s) + 1); strcpy(s, r->s); strcpy(s + a, w.s); xf(w.s); xf(r->s); sets(r, s);
}
static void efld(N *n, Val *r) {
  i32 k = evi(n->a); char *s;
  if (k < 0) aerr("bad field number", 0);
  if (!k) { join(); s = rec; } else { fsplit_(k > 0xFFFF ? 0xFFFF : (u16)k); if (k > (i32)nf) { r->t = T_UN; return; } s = fld[(u16)k - 1]; }
  r->t = T_IN; r->s = sdup(s);
}
static void eget(N *n, Val *r) {
  Str *f; char *l; Val w;
  if (!n->x) l = nextrec();
  else {
    evs(n->b, &w); f = file(w.s, n->x == 1 ? 4 : 5); xf(w.s);
    if (!f) { setn(r, -1); return; }
    l = readrec(f); if (l && n->x == 2) nr++;
  }
  if (!l) { setn(r, 0); return; }
  if (n->a) { w.t = T_IN; w.s = l; store(n->a, &w); xf(l); } else setrec(l);
  setn(r, 1);
}
static void emat(N *n, Val *r) { Val w; evs(n->a, &w); setn(r, matches(n->b, w.s) != n->x); xf(w.s); }
static void eidx(N *n, Val *r) {
  char *s;
  if (n->op == O_IN) { s = key(n->a); setn(r, afind(arr(n->b), s, 0) != 0); }
  else { s = key(n->b); vcopy_(r, &afind(arr(n->a), s, 1)->v); }
  xf(s);
}
void BANKED(ak_eval)(N *n, Val *r) {
  for (;;) switch (n->op) {
  case O_NUM: r->t = T_NUM; r->n = *(Num *)n->a; return;
  case O_STR: sets(r, sdup((char *)n->a)); return;
  case O_RE: join(); setn(r, find((char *)n->a, rec, 0)); return;
  case O_VAR: if (n->x) { fsplit(); setn(r, nf); return; }
    if ((Sym *)n->a == s_nr || (Sym *)n->a == s_fnr) nrs();
  case O_LOC: vcopy_(r, cell(n)); return;
  case O_LST: if (!n->x) aerr("a list where a value is needed", 0); n = n->a; continue;
  case O_FLD: efld(n, r); return;
  case O_IN: case O_IDX: eidx(n, r); return;
  case O_ASG: easg(n, r); return;
  case O_COND: n = truth(n->a) ? n->b : n->c; continue;
  case O_OR: case O_AND: case O_NOT: case O_REL: setn(r, truth(n)); return;
  case O_MAT: emat(n, r); return;
  case O_CAT: ecat(n, r); return;
  case O_BIN: ebin(n, r); return;
  case O_NEG: case O_POS: evn(n->a, &r->n); r->t = T_NUM; if (n->op == O_NEG) r->n.m = -r->n.m; return;
  case O_PRE: case O_POST: einc(n, r); return;
  case O_CALL: call(n, r); return;
  case O_BI: bi(n->x, n->b ? n->b : n->a, r); return;
  case O_GETL: eget(n, r); return;
  default: return;
  }
}
/* ---- statements; the result: how it ended */
enum { E_OK, E_BRK, E_CONT, E_NEXT, E_EXIT, E_RET };
static void print(N *n) {
  Val v; Str *o = fd[1]; N *a; char *t = 0;
  if (n->op == S_PRINTF) { evs(n->a, &v); t = fmtv(v.s, n->a->d, 0); xf(v.s); }
  if (n->b) { Str *f; evs(n->b, &v); f = file(v.s, n->x); xf(v.s); fd[1] = f; }
  if (t) { outs(t); xf(t); }
  else {
    if (!n->a) { join(); outs(rec); }
    for (a = n->a; a; a = a->d) {
      Str *f = fd[1]; fd[1] = o; eval(a, &v); str_(&v, s_ofmt); fd[1] = f;
      outs(v.s); xf(v.s); if (a->d) outs(symstr(s_ofs));
    }
    outs(symstr(s_ors));
  }
  fd[1] = o;
}
static i16 loop(i16 r) { return r == E_BRK ? E_OK : r; }
static i16 run(N *n) {
  i16 r; Val v;
  for (; n; n = n->d) {
    r = E_OK;
    switch (n->op) {
    case S_EXPR: eval(n->a, &v); vfree(&v); break;
    case S_PRINT: case S_PRINTF: print(n); break;
    case S_IF: if (truth(n->a)) r = run(n->b); else if (n->c) r = run(n->c); break;
    case S_BLK: r = run(n->a); break;
    case S_WHILE: while (truth(n->a)) { chkint(); r = run(n->b); if (r && r != E_CONT) break; r = E_OK; } r = loop(r); break;
    case S_DO: do { chkint(); r = run(n->b); if (r && r != E_CONT) break; r = E_OK; } while (truth(n->a)); r = loop(r); break;
    case S_FOR:
      if (n->a) run(n->a);
      while (!n->b || truth(n->b)) { chkint(); r = run(n->c->b); if (r && r != E_CONT) break; r = E_OK; if (n->c->a) run(n->c->a); }
      r = loop(r); break;
    case S_FORIN: {
      Arr *a = arr(n->b); Ent_ *e, *l = a->last;
      a->loop++;
      for (e = a->first; e; e = e->d) {
        if (!e->dead) { v.t = T_IN; v.s = e->k; store(n->a, &v); r = run(n->c); if (r && r != E_CONT) break; r = E_OK; }
        if (e == l) break;
      }
      if (!--a->loop && a->dead) apurge(a);
      r = loop(r); break; }
    case S_NEXT: return E_NEXT;
    case S_EXIT: if (n->a) xst = (i16)evi(n->a); return E_EXIT;
    case S_RET: if (n->a) { eval(n->a, &v); vfree(&rv); rv = v; } return E_RET;
    case S_BRK: return E_BRK;
    case S_CONT: return E_CONT;
    case S_DEL: { Arr *a = arr(n->a); if (n->b) { char *k = key(n->b); adel(a, k); xf(k); } else aclear(a); break; }
    }
    if (tr_pend) return E_EXIT;
    if (r) return r;
  }
  return E_OK;
}
static i16 rules(u8 op) {               /* the BEGIN or END rules, or the others for a record */
  N *n; i16 r = E_OK; Val v; u8 go;
  for (n = ak_rules; n; n = n->d) {
    if (op == R_PAT ? n->op != R_PAT && n->op != R_RNG : n->op != op) continue;
    go = 1;
    if (op == R_PAT && n->a) {
      if (n->op == R_PAT || !n->x) go = truth(n->a);
      if (n->op == R_RNG && go) n->x = !truth(n->b);
    }
    if (!go) continue;
    if (n->c) { r = run(n->c); if (r == E_NEXT) return E_OK; if (r == E_EXIT) return r; }
    else { join(); outs(rec); outs(symstr(s_ors)); }
  }
  (void)v;
  return E_OK;
}
static Sym *spec(cc *n, cc *v) { char *t = sdup(n); Sym *s = ak_sym(t); xf(t); if (v) sets(&s->v, sdup(v)); return s; }
static void ase(Arr *a, cc *k, cc *v) { Ent_ *e = afind(a, k, 1); vfree(&e->v); e->v.t = T_IN; e->v.s = sdup(v); }
static Arr *sarr(cc *n) { Sym *s = spec(n, 0); N t; memset(&t, 0, sizeof t); t.op = O_VAR; t.a = (N *)s; return arr(&t); }
static void finish(void) {
  Sym *s;
  oclose(0);
  if (in) str_close(in); in = 0;
  for (s = ak_syms; s; s = s->next) vfree(&s->v);
  clrf(); xf(fld); xf(rec); fld = 0; rec = 0; fcap = 0;
  ak_free(0); awk_on = 0;
}
i16 BANKED(c_awk)(i16 n, char **v) {
  i16 i, r; char *fs = 0, *prog = 0; u8 any = 0, w = 0; N *q; static Str *so, *si;   /* (static: setjmp) */
  if (awk_on) { errs("awk", "cannot run inside awk", 0); return 2; }
  awk_on = 1; ak_free(1); outs_ = 0; in = 0; rec = 0; fld = 0; nf = fcap = 0; split_ = dirty = 0; frame = 0; rv.t = T_UN;
  nr = fnr = 0; seed = oseed = 0; xst = 0; used = nostd = 0;
  bsp0 = bsp; so = fd[1]; si = fd[0];
  if (setjmp(jb)) { bsp = bsp0; fd[1] = so; fd[0] = si; { Out *o; for (o = outs_; o; o = o->next) if (o->k == 3) o->k = 4; } finish(); return 2; }
  rec = sdup("");
  s_fs = spec("FS", " "); s_rs = spec("RS", "\n"); s_ofs = spec("OFS", " "); s_ors = spec("ORS", "\n"); s_sub = spec("SUBSEP", "\034");
  s_ofmt = spec("OFMT", "%.6g"); s_cfmt = spec("CONVFMT", "%.6g"); s_nr = spec("NR", 0); s_fnr = spec("FNR", 0); ak_nf = spec("NF", 0);
  s_rst = spec("RSTART", 0); s_rl = spec("RLENGTH", 0); s_fn = spec("FILENAME", 0);
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) {
    char o = v[i][1], *a;
    if (o == '-') { i++; break; }
    if (o != 'F' && o != 'v' && o != 'f') { errs("awk", v[i], "invalid option (-F fs, -v var=value, -f file)"); finish(); return 2; }
    a = v[i] + 2; if (!*a) { if (++i >= n) { errs("awk", 0, "an option needs a value"); finish(); return 2; } a = v[i]; }
    if (o == 'F') fs = a;
    else if (o == 'v') { if (!cmdarg(a)) aerr(a, "not a variable"); }
    else {
      Str *f = str_open(a, 0), *m; Sb b; i16 c;
      if (!f) { errfs("awk", a); finish(); return 2; }
      (void)m; sb_init(&b); while ((c = sgetc(f)) >= 0) sb_c(&b, (char)c); str_close(f);
      prog = sb_done(&b); any = 1; w = ak_parse(prog); xf(prog);
      if (w) { finish(); return 2; }
    }
  }
  if (!any) {
    if (i >= n) { errs("usage", "awk [-F fs] [-v var=value] 'program' [file ...]", 0); finish(); return 2; }
    if (ak_parse(v[i++])) { finish(); return 2; }
  }
  if (fs) { vfree(&s_fs->v); sets(&s_fs->v, eq(fs, "t") ? sdup("\t") : esc_text(fs, 1)); }
  { Arr *a = sarr("ARGV"); char t[8]; i16 k; ase(a, "0", "awk"); for (k = i; k < n; k++) { ltoa10(k - i + 1, t); ase(a, t, v[k]); } setn(&spec("ARGC", 0)->v, n - i + 1); }
  { Arr *a = sarr("ENVIRON"); Var *x; for (x = vars; x; x = x->next) if ((x->fl & VF_X) && x->val) ase(a, x->name, x->val); }
  args = v; nargs = n; argi = i;
  r = rules(R_BEGIN);
  for (q = ak_rules, w = 0; q; q = q->d) if (q->op != R_BEGIN) w = 1;
  if (w && r != E_EXIT) {
    char *l;
    while ((l = nextrec()) != 0) { setrec(l); r = rules(R_PAT); if (r == E_EXIT) break; }
    i = xst;
  }
  if (w) rules(R_END);
  finish();
  return xst;
}
