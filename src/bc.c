/* bc: a calculator with numbers of any length (as the GNU bc). A program is run straight from its text */
#include "bc.h"
typedef struct El { struct El *next; u16 i; N *v; } El;
typedef struct V { struct V *next; char *name; N *v; El *el; u8 lvl, arr; } V;        /* the variables; those of a function stand in front */
typedef struct F { struct F *next; char *name, *body; } F;      /* body: from the ( of the parameters */
cc *tp; char bc_nul[4]; static V *vs; static F *fs; static N *ret_, *last;
u8 quiet, er, col; u16 sc, ib, obase; static u8 ex, fl, lvl;       /* ex: 0 = only read over the text; fl: what ends a statement */
enum { F_BRK = 1, F_CONT, F_RET, F_QUIT };

/* ---- reading ------------------------------------------------------ */
static void ws(void) { for (;;) { while (*tp == ' ' || *tp == '\t' || *tp == '\r' || (*tp == '\\' && tp[1] == '\n')) tp += *tp == '\\' ? 2 : 1; if (*tp == '/' && tp[1] == '*') { tp += 2; while (*tp && !(*tp == '*' && tp[1] == '/')) tp++; if (*tp) tp += 2; } else if (*tp == '#') while (*tp && *tp != '\n') tp++; else return; } }
static u8 is(char c) { ws(); if (*tp != c) return 0; tp++; return 1; }
static void need(char c) { if (!is(c)) err("syntax error"); }
static char *name(void) { char *t; cc *q; ws(); q = tp; while ((*tp >= 'a' && *tp <= 'z') || isdg(*tp) || *tp == '_') tp++; t = xm(tp - q + 1); memcpy(t, q, tp - q); t[tp - q] = 0; return t; }
static u8 kw(cc *w) { u8 n = strlen(w); ws(); if (memcmp(tp, w, n) || (tp[n] >= 'a' && tp[n] <= 'z') || tp[n] == '_' || isdg(tp[n])) return 0; tp += n; return 1; }
static V *var(cc *n, u8 arr) {
  V *v, **q;
  for (q = &vs; (v = *q) != 0; q = &v->next) if (v->arr == arr && eq(v->name, n)) return v;
  v = xm(sizeof(V)); memset(v, 0, sizeof(V)); v->name = sdup(n); v->arr = arr; *q = v;
  return v;
}
static N **elem(V *v, u16 i) { El *e; for (e = v->el; e; e = e->next) if (e->i == i) return &e->v; e = xm(sizeof(El)); e->i = i; e->v = 0; e->next = v->el; v->el = e; return &e->v; }
static void vfree(V *v) { El *e, *f; for (e = v->el; e; e = f) { f = e->next; xf(e->v); xf(e); } xf(v->v); xf(v->name); xf(v); }
static N *expr(u8 lev); static void stmt(void); static void block(void);
static N *none(void) { return new_(0, 0); }
static u8 deepn;
static u8 deep(void) {                  /* 1: no more room on the stack */
#ifdef HOST
  if (deepn > 200) { err("too deep"); return 1; }
#else
  u8 here; if ((u16)&here < 0xF380u) { err("too deep"); return 1; }
#endif
  return 0;
}
static N *call(char *nm) {              /* behind the name, before the ( */
  F *f; V *nw = 0, *v, **q; N *a; u8 k = 0; cc *back; u8 oe;
  if (deep()) return none();
  for (f = fs; f; f = f->next) if (eq(f->name, nm)) break;
  if (ex && !f) { err("no such function"); return none(); }
  need('('); back = f ? f->body : 0; if (back) back++;
  while (!er && !is(')')) {             /* the arguments: their values, then the variables of the function in front of the others */
    if (k && !is(',')) { err("syntax error"); break; }
    k++; a = expr(0);
    if (ex) {
      cc *o = tp; v = xm(sizeof(V)); memset(v, 0, sizeof(V)); tp = back; v->name = name(); v->v = a; v->lvl = lvl + 1; if (!v->name[0]) { err("wrong number of arguments"); } is(','); back = tp;
      if (er) { vfree(v); break; }
      tp = o; v->next = nw; nw = v;
    } else xf(a);
  }
  if (!ex || er) { while (nw) { v = nw->next; vfree(nw); nw = v; } return none(); }
  { cc *o = tp; char *body; N *r;
    tp = back; if (!is(')')) err("wrong number of arguments");
    body = sdup(f->body); tp = er ? bc_nul : body + (tp - f->body);         /* (the function may be defined again while it runs) */
    for (q = &nw; *q; q = &(*q)->next) ; *q = vs; vs = nw; lvl++; deepn++;
    ws(); while (*tp == '\n') { tp++; ws(); }
    oe = fl; fl = 0; r = ret_; ret_ = 0; block();
    if (fl != F_QUIT) fl = oe;
    a = ret_; ret_ = r;
    while (vs && vs->lvl == lvl) { v = vs->next; vfree(vs); vs = v; }
    lvl--; deepn--; xf(body); if (!er) tp = o; }
  return a ? a : none();
}
typedef struct { u8 k; V *v; u16 i; } Lv;      /* a place: 1 variable, 2 element, 3 scale, 4 ibase, 5 obase, 6 last */
static N *lget(Lv *l) {
  N *a;
  switch (l->k) {
  case 1: a = l->v->v; break;
  case 2: a = *elem(l->v, l->i); break;
  case 3: return inum(sc); case 4: return inum(ib); case 5: return inum(obase);
  default: a = last;
  }
  return a ? cpy(a) : none();
}
static void lset(Lv *l, N *a) {         /* takes a */
  N **q; u16 v;
  if (er) { xf(a); return; }
  switch (l->k) {
  case 1: q = &l->v->v; break; case 2: q = elem(l->v, l->i); break; case 6: q = &last; break;
  default:
    v = toint(a); if (a->n) v = 0;
    if (l->k == 3) { if (v > 9999) err("scale is too big"); else sc = v; }
    else if (l->k == 4) ib = v < 2 ? 2 : v > 16 ? 16 : v;
    else obase = v < 2 ? 2 : v > 9999 ? 9999 : v;
    xf(a); return;
  }
  xf(*q); *q = a;
}
static u8 asg;                          /* the last expression was an assignment: nothing is printed */
static N *prim(void) {
  Lv l; N *a, *b; char *t; u8 k, i; char c;
  ws(); c = *tp; asg = 0;
  if (deep()) return none();
  if (c == '(') { tp++; a = expr(0); need(')'); asg = 0; return a; }
  if (c == '-' && tp[1] != '-') { tp++; a = prim(); asg = 0; if (!zero(a)) a->n ^= 1; return a; }
  if (isdg(c) || (c >= 'A' && c <= 'F') || (c == '.' && (isdg(tp[1]) || (tp[1] >= 'A' && tp[1] <= 'F')))) return bn_const();
  k = 0;
  if ((c == '+' || c == '-') && tp[1] == c) { k = c; tp += 2; ws(); }
  if (*tp == '.') { tp++; l.k = 6; goto place; }
  t = name();
  if (!t[0]) { xf(t); err("syntax error"); return none(); }
  ws(); l.k = 0;
  if (*tp == '(') {
    static cc *const bf[] = { "length", "scale", "sqrt", "read" };
    for (i = 0; i < 4; i++) if (eq(t, bf[i])) break;
    if (i < 3) {
      tp++; a = expr(0); need(')'); xf(t);
      if (er || !ex) return a;
      if (i == 2) { b = bn_sqrt(a); xf(a); return b; }
      k = 0; if (i) b = inum(a->s); else b = inum(a->l + a->s ? a->l + a->s : 1);
      xf(a); return b;
    }
    if (i == 3) { xf(t); tp++; need(')'); if (!ex) return none(); con_flush(); t = fd[0] ? sgets_(fd[0]) : 0; if (!t) return none(); { cc *o = tp; tp = t; a = expr(3); if (!er) tp = o; } xf(t); return a; }
    a = call(t); xf(t); asg = 0; return a;
  }
  if (eq(t, "scale")) l.k = 3; else if (eq(t, "ibase")) l.k = 4; else if (eq(t, "obase")) l.k = 5; else if (eq(t, "last")) l.k = 6;
  else if (*tp == '[') { tp++; a = expr(0); need(']'); l.k = 2; if (ex && !er) { l.i = toint(a); if (a->n || l.i == 0xFFFF) err("wrong index"); l.v = var(t, 1); } xf(a); }
  else { l.k = 1; if (ex) l.v = var(t, 0); }
  xf(t);
place:
  ws();
  if (er) return none();
  if (k || ((*tp == '+' || *tp == '-') && tp[1] == *tp)) {
    c = k ? k : *tp; if (!k) tp += 2;
    if (!ex) return none();
    a = lget(&l); { N *r = bn_op(c, cpy(a), inum(1)); if (k) { xf(a); a = cpy(r); } lset(&l, r); }
    asg = 0; return a;
  }
  c = *tp;
  if (c == '=' && tp[1] != '=') tp++;
  else if (c && strchr("+-*/%^", c) && tp[1] == '=') tp += 2;
  else return ex ? lget(&l) : none();
  a = c != '=' && ex ? lget(&l) : 0;    /* (the old value first: a+=a++) */
  b = expr(4);                          /* (a=3<4 is (a=3)<4) */
  if (a) b = bn_op(c, a, b);
  if (ex && !er) { if (!er) lset(&l, cpy(b)); if (l.k > 2 && l.k < 6 && !er) { xf(b); b = lget(&l); } }
  asg = 1;
  return b;
}
/* the levels: 0 ||, 1 &&, 2 !, 3 compare, 4 + -, 5 * / %, 6 ^ */
static u8 binop(u8 lev) {               /* the operator of this level or 0; it is taken */
  char c, d; ws(); c = *tp; d = tp[1];
  switch (lev) {
  case 0: if (c == '|' && d == '|') { tp += 2; return 1; } break;
  case 1: if (c == '&' && d == '&') { tp += 2; return 1; } break;
  case 3: if (c == '<' || c == '>') { tp++; if (*tp == '=') { tp++; return c == '<' ? 2 : 4; } return c == '<' ? 1 : 3; } if (d == '=' && (c == '=' || c == '!')) { tp += 2; return c == '=' ? 5 : 6; } break;
  case 4: if ((c == '+' || c == '-') && d != '=' ) { tp++; return c; } break;
  case 5: if ((c == '*' || c == '/' || c == '%') && d != '=') { tp++; return c; } break;
  case 6: if (c == '^' && d != '=') { tp++; return c; } break;
  }
  return 0;
}
static N *expr(u8 lev) {
  N *a, *b; u8 o, r, e2;
  if (lev == 2 || lev < 3) { ws(); if (*tp == '!' && tp[1] != '=') { tp++; a = expr(2); asg = 0; r = zero(a); xf(a); a = inum(r); if (lev == 2) return a; o = 3; goto more; } }
  if (lev == 6) { a = prim(); if ((o = binop(6)) != 0) { b = expr(6); asg = 0; if (ex) return bn_op(o, a, b); xf(b); } return a; }
  o = 5; a = expr(6);
more:                                   /* o: the tightest level that is still open */
  for (;;) {
    u8 l = o, op = 0;
    for (; ; l--) { if (l != 2 && (op = binop(l)) != 0) break; if (l == lev || !l) break; }
    if (!op) return a;
    if (er) return a;
    if (l < 2) {                        /* && and ||: the right side only if it matters */
      r = !zero(a); xf(a); e2 = ex; if (r != l) ex = 0;
      b = expr(l + 1); if (ex) r = !zero(b); ex = e2; asg = 0; xf(b); a = inum(r);
    } else {
      b = expr(l + 1); asg = 0;
      if (l == 3) { i8 c = bn_cmp(a, b); xf(a); xf(b); r = op == 1 ? c < 0 : op == 2 ? c <= 0 : op == 3 ? c > 0 : op == 4 ? c >= 0 : op == 5 ? !c : c != 0; a = inum(r); }
      else if (ex) a = bn_op(op, a, b); else xf(b);
    }
    o = l;
  }
}
/* ---- statements --------------------------------------------------- */
static u8 cond(void) { N *a = expr(0); u8 r = !zero(a); xf(a); return r; }
static void eol(void) { for (;;) { ws(); if (*tp == ';' || *tp == '\n') tp++; else return; } }
static void skipst(void) { u8 o = ex; ex = 0; stmt(); ex = o; }        /* over a statement */
static void body(u8 run) { ws(); while (*tp == '\n') { tp++; ws(); } if (run) stmt(); else skipst(); }
static void och(char c) { if (c == '\n') col = 0; else if (++col == 69) { outs("\\\n"); col = 1; } outc(c); }
static void str_(u8 esc) {              /* "..." */
  char c;
  for (tp++; *tp && *tp != '"'; tp++) {
    c = *tp;
    if (esc && c == '\\' && tp[1]) { static cc a[] = "abfnqrt\\"; static cc b[] = "\007\010\014\n\"\r\t\\"; cc *q; tp++; q = strchr(a, *tp); if (q) c = b[q - a]; else { if (ex) och('\\'); c = *tp; } }
    if (ex) och(c);
  }
  if (*tp) tp++; else err("the string has no end");
}
static void block(void) {               /* { ... } */
  if (!is('{')) { err("syntax error"); return; }
  for (;;) { eol(); if (er) return; if (*tp == '}') { tp++; return; } if (!*tp) { err("} is missing"); return; } if (fl) skipst(); else stmt(); ws(); if (!er && *tp != ';' && *tp != '\n' && *tp != '}' && tp[-1] != '}') { err("syntax error"); return; } }
}
static void define(void) {
  char *n; cc *q; F *f; u8 k = 1;
  kw("void"); n = name(); ws(); q = tp; if (!n[0] || *tp != '(') { xf(n); err("syntax error"); return; }
  while (*tp && *tp != '{') tp++;
  if (!*tp) { xf(n); err("syntax error"); return; }
  tp++;
  while (*tp && k) { if (*tp == '"') { tp++; while (*tp && *tp != '"') tp++; if (!*tp) break; } else if (*tp == '/' && tp[1] == '*') { ws(); continue; } else if (*tp == '{') k++; else if (*tp == '}') k--; tp++; }
  for (f = fs; f; f = f->next) if (eq(f->name, n)) break;
  if (f) { xf(f->body); xf(n); } else { f = xm(sizeof(F)); f->name = n; f->next = fs; fs = f; }
  f->body = xm(tp - q + 1); memcpy(f->body, q, tp - q); f->body[tp - q] = 0;
}
static void stmt(void) {
  N *a; cc *c1, *st, *q; u8 r;
  ws(); if (deep()) return;
  chkint();
  if (*tp == '{') { block(); return; }
  if (*tp == '"') { str_(0); return; }
  if (*tp == ';' || *tp == '\n' || !*tp) return;
  if (*tp >= 'a' && *tp <= 'z') {
    if (kw("if")) {
      need('('); r = cond(); need(')'); if (er) return;
      r = r && ex; body(r); q = tp; ws();
      if (er) return;
      if (*tp == ';') { tp++; ws(); }     /* (; else) */
      if (kw("else")) body(ex && !r && !fl); else tp = q;
      return;
    }
    if (kw("while")) {
      c1 = tp; if (*tp != '(') ws();
      for (;;) {
        tp = c1; need('('); r = cond(); need(')'); if (er) return;
        if (!r || !ex) break;
        body(1); if (er) return;
        if (fl == F_CONT) fl = 0; if (fl) break;
      }
      if (fl != F_BRK && !fl) { body(0); return; }
      tp = c1; { u8 o = ex; ex = 0; need('('); cond(); need(')'); ex = o; } body(0);
      if (fl == F_BRK) fl = 0;
      return;
    }
    if (kw("for")) {
      need('('); ws(); if (*tp != ';') { a = expr(0); xf(a); } need(';'); c1 = tp;
      for (;;) {
        tp = c1; ws(); r = 1; if (*tp != ';') r = cond(); need(';'); st = tp;
        { u8 o = ex; ex = 0; ws(); if (*tp != ')') { a = expr(0); xf(a); } need(')'); ex = o; }
        if (er) return;
        if (!r || !ex) { body(0); return; }
        body(1); if (er) return;
        if (fl == F_CONT) fl = 0;
        if (fl) { if (fl == F_BRK) fl = 0; return; }       /* (p stands behind the body: a statement that was cut short is read to its end) */
        tp = st; ws(); if (*tp != ')') { a = expr(0); xf(a); }
      }
    }
    if (kw("break")) { if (ex) fl = F_BRK; return; }
    if (kw("continue")) { if (ex) fl = F_CONT; return; }
    if (kw("return")) { ws(); a = *tp == ';' || *tp == '\n' || *tp == '}' || !*tp ? 0 : expr(0); if (ex && !er) { if (!lvl) err("return is not in a function"); xf(ret_); ret_ = a; fl = F_RET; } else xf(a); return; }
    if (kw("quit") || kw("halt")) { if (ex) fl = F_QUIT; return; }
    if (kw("auto")) {
      do {
        char *n = name(); V *v;
        r = 0; if (is('[')) { need(']'); r = 1; }
        if (!ex || er) { xf(n); continue; }
        if (!lvl) err("auto is not in a function");
        v = xm(sizeof(V)); memset(v, 0, sizeof(V)); v->name = n; v->arr = r; v->lvl = lvl; v->next = vs; vs = v;
      } while (is(','));
      return;
    }
    if (kw("print")) { do { ws(); if (*tp == '"') str_(1); else { a = expr(0); if (ex && !er) { bn_out(a); xf(last); last = a; } else xf(a); } } while (!er && is(',')); return; }
    if (kw("limits") || kw("warranty")) return;
    if (kw("define")) { define(); return; }
  }
  a = expr(0);
  if (ex && !er && !asg) { bn_out(a); nl(); col = 0; xf(last); last = a; } else xf(a);
}
/* a text: whole statements; what a mistake leaves over is thrown away up to the next line */
static void run(char *t) {
  cc *q = t;
  while (*q && fl != F_QUIT) {
    tp = q; er = 0; ex = 1; fl = 0; lvl = 0; deepn = 0;
    eol(); if (!*tp) break;
    q = tp;
    stmt();
    if (!er) { ws(); if (*tp && *tp != ';' && *tp != '\n' && tp[-1] != '}') err("syntax error"); }
    if (fl == F_BRK || fl == F_CONT || fl == F_RET) fl = 0;
    if (er) { while (vs && vs->lvl) { V *v = vs->next; vfree(vs); vs = v; } tp = q; er = ex = 0; quiet = 1; stmt(); quiet = 0; if (!er) q = tp; while (*q && *q != '\n') q++; status = 1; } else q = tp;
  }
}
static cc lib1[] =
"scale=20\n"
"define e(x){auto n,m,o,t,a,i,q\no=scale;if(x<0){n=1;x=-x}\nq=o+8+.44*x;scale=q;while(x>1){m+=1;x/=2;scale+=1}\nt=1+x;a=x;for(i=2;1;i++){a=a*x/i;if(a==0)break;t+=a}\nwhile(m){t*=t;m-=1}\nif(n)t=1/t\nscale=o;return t/1}\n"
"define l(x){auto f,o,v,n,m,e,i\no=scale;if(x<=0)return (1-10^o)/1\nscale=o+8;f=2;while(x>=2){f*=2;x=sqrt(x)}\nwhile(x<=.5){f*=2;x=sqrt(x)}\nv=n=(x-1)/(x+1);m=n*n;for(i=3;1;i+=2){n*=m;e=n/i;if(e==0)break;v+=e}\nv*=f;scale=o;return v/1}\n"
"define a(x){auto o,n,k,t,v,i,m,e,c\nn=1;if(x<0){n=-1;x=-x}\no=scale;scale=o+8;if(x>.2){c=a(.2)}\nwhile(x>.2){k+=1;x=(x-.2)/(1+x*.2)}\nv=t=x;m=-x*x;for(i=3;1;i+=2){t*=m;e=t/i;if(e==0)break;v+=e}\nv+=k*c;scale=o;return n*v/1}\n"
"define s(x){auto o,n,v,t,i,m,p\no=scale;scale=1.1*o+4;p=a(1);if(x<0){n=1;x=-x}\nscale=0;v=(x/p+2)/4;x=x-4*v*p;if(v%2)x=-x\nscale=o+6;v=t=x;m=-x*x;for(i=3;1;i+=2){t*=m/(i*(i-1));if(t==0)break;v+=t}\nscale=o;if(n)return -v/1\nreturn v/1}\n"
"define c(x){auto v,o\no=scale;scale=scale*1.2+1;v=s(x+a(1)*2);scale=o;return v/1}\n"
"define j(n,x){auto o,g,i,v,t,m,k\no=scale;scale=0;n/=1;if(n<0){n=-n;if(n%2)g=1}\nk=1;for(i=2;i<=n;i++)k*=i\nscale=1.5*o+10+length(k);k=(x/2)^n/k;v=t=1;m=-x*x/4;for(i=1;1;i++){t=t*m/i/(n+i);if(t==0)break;v+=t}\nv*=k;scale=o;if(g)return -v/1\nreturn v/1}\n";
static void feed_(Str *s) {             /* line by line; a { or a comment goes on in the next one */
  Sb b; char *l, *q; u8 cm = 0, st = 0; i16 k = 0;
  sb_init(&b);
  while (fl != F_QUIT) {
    con_flush(); l = sgets_(s); if (!l) break;
    for (q = l; *q; q++) {
      if (cm) { if (*q == '*' && q[1] == '/') { cm = 0; q++; } }
      else if (st) { if (*q == '"') st = 0; }
      else if (*q == '"') st = 1;
      else if (*q == '/' && q[1] == '*') { cm = 1; q++; }
      else if (*q == '#') break;
      else if (*q == '{') k++; else if (*q == '}') k--;
    }
    sb_s(&b, l); sb_c(&b, '\n'); if (k < 0) k = 0; q = l + strlen(l);
    if (!cm && !st && !k && !(q > l && q[-1] == '\\')) { xf(l); l = sb_done(&b); run(l); xf(l); sb_init(&b); } else xf(l);
  }
  l = sb_done(&b); if (l[0] && fl != F_QUIT) run(l); xf(l);
}
i16 BANKED(c_bc)(i16 n, char **v) {     /* bc [-lqs] [file ...] */
  i16 i; cc *q; Str *s; F *f;
  vs = 0; fs = 0; ret_ = last = 0; er = fl = lvl = col = quiet = 0; sc = 0; ib = obase = 10; status = 0; deepn = 0; memset(bc_nul, 0, 4);
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (q = v[i] + 1; *q; q++) {
    if (*q == 'l') { char *t = sdup(lib1); run(t); xf(t); } else if (*q != 'q' && *q != 's' && *q != 'i') { errs("usage", v[0], "[-l] [file ...]   (-l: s c a l e j, scale 20)"); return 2; }
  }
  for (; i < n && fl != F_QUIT; i++) {
    if (!(s = str_open(v[i], 0))) { errfs(v[0], v[i]); status = 1; break; }
    feed_(s); str_close(s);
  }
  if (i >= n && fl != F_QUIT && fd[0]) feed_(fd[0]);
  while (vs) { V *w = vs->next; vfree(vs); vs = w; }
  while (fs) { f = fs->next; xf(fs->name); xf(fs->body); xf(fs); fs = f; }
  xf(last); xf(ret_);
  return status;
}
