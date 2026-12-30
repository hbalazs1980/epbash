/* basc: the words of a line, the names, the expressions and the code that comes out (see basc.h). Numbers are in A, HL, texts at HL (basrt.s) */
#include "basc.h"
static Bc *b;
static u8 bx_expr(void);
#define tk b->tk
#define tb b->tb
/* ---- errors: only the first one of a line */
static void er(u8 e) { if (!b->err) b->err = e; tk = T_END; }
/* ---- the code: three segments, the last bytes in cb */
static void sg(u8 wr, u16 a, void *p, u8 n) {      /* the bytes at the address a */
  char *q = p; u8 k; u16 o;
  a -= 0x100;
  while (n) {
    o = a & 0x3FFF; k = 0x4000 - o < n ? (u8)(0x4000 - o) : n;
    if (wr) far_wr(b->cs[a >> 14], o, q, k); else far_rd(b->cs[a >> 14], o, q, k);
    a += k; q += k; n -= k;
  }
}
static void bx_flush(void) {
  if (!b->cn) return;
  if ((u16)(b->pb - 0x100 + b->cn) > 0xBE00) { er(X_BIG); b->cn = 0; b->pc = b->pb; return; }
  { u8 g = (u8)((u16)(b->pb - 0x100 + b->cn - 1) >> 14);
    if (g + 2 > b->sg->nseg) { if (!(b->cs[g] = (u8)seg_mc())) { er(X_MEM); b->cn = 0; b->pc = b->pb; return; } b->sg->nseg = g + 2; } }
  sg(1, b->pb, b->cb, b->cn); b->pb += b->cn; b->cn = 0;
}
static void by(u8 v) { if (b->cn == 128) bx_flush(); b->cb[b->cn++] = v; b->pc++; }
static void wo(u16 v) { by((u8)v); by(v >> 8); }
static void op_(u8 op, u16 v) { by(op); wo(v); }
static void call(u16 a) { op_(0xCD, a); }
static void patch(u16 at, u16 v) {
  u16 n;
  while (at) {
    if (at < b->pb) {
      if (at + 1 >= b->pb) bx_flush();
      sg(0, at, &n, 2); sg(1, at, &v, 2);
    } else { char *q = b->cb + (at - b->pb); n = (u8)q[0] | (u16)(u8)q[1] << 8; q[0] = (char)v; q[1] = (char)(v >> 8); }
    at = n;
  }
}
static u16 jmp(u8 op, u16 ch) { op_(op, ch); return b->pc - 2; }
/* ---- the words */
static u8 number(char *q) {             /* q: digits. nv: as in basrt.s; the characters used */
  char *s = q; u8 h = 0, seen = 0, pt = 0, i; i16 e = 0, x = 0; u8 d[10]; u8 *v = b->nv;
  memset(d, 0, 10);
  for (;; q++) {
    if (*q == '.') { if (pt) break; pt = 1; continue; }
    if (!isdg(*q)) break;
    seen = 1; i = *q - '0';
    if (!h && !i) { if (pt) e--; continue; }
    if (h < 10) d[h] = i; if (h < 11) h++;
    if (!pt) e++;
  }
  if (!seen) return 0;
  if ((*q & 0xDF) == 'E') {
    char *r = q + 1; u8 ng = 0; if (*r == '-') { ng = 1; r++; } else if (*r == '+') r++;
    if (isdg(*r)) { while (isdg(*r)) { if (x < 200) x = x * 10 + (*r - '0'); r++; } e += ng ? -x : x; q = r; }
  }
  memset(v, 0, 6);
  if (h) {
    if (e > 0 && e < 6) {               /* a whole number? */
      u32 w = 0; for (i = 0; i < 10; i++) if (i < e) w = w * 10 + d[i]; else if (d[i]) break;
      if (i == 10 && w < 32768) { v[1] = (u8)w; v[2] = (u8)(w >> 8); return (u8)(q - s); }
    }
    e += 63;
    if (e > 126) er(X_NUM);
    if (e > 0) { v[0] = (u8)e; for (i = 0; i < 5; i++) v[5 - i] = d[i * 2] << 4 | d[i * 2 + 1]; }
  }
  return (u8)(q - s);
}
static void next(void) {
  char *p = b->p, c; u8 n = 0;
  while (*p == ' ' || *p == 9) p++;
  b->tp = p; c = *p; b->tl = 0;
  if (!c || c == '!' || b->err) { tk = T_END; b->p = p; return; }
  if (isal(c) && c != '_') {
    do { if (n < NAMEL) tb[n++] = up(c); else er(X_LONG); c = *++p; } while (isid(c));
    if (c == '$') { tb[n++] = c; p++; }
    tb[n] = 0; b->tl = n; tk = T_ID; b->p = p; return;
  }
  if (isdg(c) || (c == '.' && isdg(p[1]))) { b->p = p + number(p); if (tk != T_END || !b->err) tk = T_NUM; return; }
  p++;
  if (c == '"') {
    for (;; p++) {
      c = *p;
      if (!c) { er(X_QUOTE); return; }
      if (c == '"') { if (p[1] != '"') break; p++; }
      if (n < 254) b->sb[n++] = c;
    }
    p++; b->sb[n] = 0; b->tl = n; tk = T_STR; b->p = p; return;
  }
  tk = c;
  if ((u8)c == 0xC2 && (u8)*p == 0xA3) { p++; tk = '#'; }
  if ((u8)c == 0xA3) tk = '#';
  if (c == '<') { if (*p == '>') { p++; tk = T_NE; } else if (*p == '=') { p++; tk = T_LE; } }
  else if (c == '>') { if (*p == '=') { p++; tk = T_GE; } else if (*p == '<') { p++; tk = T_NE; } }
  else if (c == '=') { if (*p == '<') { p++; tk = T_LE; } else if (*p == '>') { p++; tk = T_GE; } }
  b->p = p;
}
static u8 is(cc *w) { return tk == T_ID && !strcmp(tb, w); }
static u8 kw(cc *w) { if (!is(w)) return 0; next(); return 1; }
static void need(u8 c) { if (tk == c) next(); else er(X_SYN); }
static u8 skip(u8 c) { if (tk != c) return 0; next(); return 1; }
/* ---- the names */
static Sym *symb(cc *n, u8 mk) {
  u8 h = 0, i; Sym *s, **q;
  for (i = 0; n[i]; i++) h = h * 5 + n[i];
  q = &b->hs[(h ^ h >> 5) & (HSH - 1)];
  for (s = *q; s; s = s->nx) if (s->nm[0] == n[0] && !strcmp(s->nm, n)) return s;
  if (!mk) return 0;
  s = xm(sizeof(Sym) + i + 1); memset(s, 0, sizeof(Sym)); memcpy(s->nm, n, i + 1);
  s->s = n[i - 1] == '$'; s->cap = 132; s->nx = *q; *q = s; s->ln = b->lno;
  return s;
}
static u16 bx_temp(u8 n) {             /* room among the variables */
  b->vtop -= n; if (b->vtop < 0x5000) { er(X_MEM); b->vtop = 0xF000; }
  return b->vtop;
}
static void slot(Sym *s) {          /* the address of a variable */
  if (s->a) return;
  if (s->k == K_ARR) s->a = bx_temp(13);
  else if (s->s) { s->a = bx_temp(s->cap); s->a = bx_temp(2); }
  else s->a = bx_temp(s->np == 99 ? 13 : 6);     /* (a REF parameter may turn out to be an array) */
}
/* ---- the functions of the language: name, result, arguments. c: a constant, x: see below */
typedef struct { cc *n, *g; u16 a; } Fn;
static const Fn fns[] = {
  { "ABS", "nn", R_nabs }, { "ACOS", "nn", R_nacos }, { "ANGLE", "nnn", R_nangle }, { "ASIN", "nn", R_nasin }, { "ATN", "nn", R_natn }, { "BIN", "nn", R_nbin }, { "BLACK", "c", 0 }, { "BLUE", "c", 36 },
  { "CEIL", "nn", R_nceil }, { "CHR$", "sn", R_schr }, { "COS", "nn", R_ncos }, { "COSH", "nn", R_ncosh }, { "COT", "nn", R_ncot }, { "CSC", "nn", R_ncsc }, { "CYAN", "c", 182 },
  { "DATE$", "s", R_sdate }, { "DEG", "nn", R_ndeg }, { "EXLINE", "n", R_nexln }, { "EXP", "nn", R_nexp }, { "EXSTRING$", "sn", R_sexst }, { "EXTYPE", "n", R_nexty }, { "FP", "nn", R_nfp }, { "FREE", "n", R_free },
  { "GREEN", "c", 146 }, { "HEX$", "ss", R_shex }, { "IN", "nn", R_in }, { "INF", "x", 1 }, { "INKEY$", "s", R_getk }, { "INT", "nn", R_nint }, { "IP", "nn", R_nip }, { "JOY", "nn", R_joy },
  { "LBOUND", "x", 2 }, { "LCASE$", "ss", R_slow }, { "LEN", "ns", R_slen }, { "LOG", "nn", R_nlog }, { "LOG10", "nn", R_nlog10 }, { "LOG2", "nn", R_nlog2 }, { "LTRIM$", "ss", R_sltr }, { "MAGENTA", "c", 109 },
  { "MAX", "nnn", R_nmax }, { "MAXLEN", "x", 5 }, { "MIN", "nnn", R_nmin }, { "MOD", "nnn", R_nmod }, { "ORD", "ns", R_sord }, { "PEEK", "nn", R_peek }, { "PI", "x", 6 }, { "POS", "x", 7 }, { "RAD", "nn", R_nrad },
  { "RED", "c", 73 }, { "REM", "nnn", R_nrem }, { "RGB", "nnnn", R_rgb }, { "RND", "x", 8 }, { "ROUND", "nnn", R_nround }, { "RTRIM$", "ss", R_srtr }, { "SEC", "nn", R_nsec }, { "SGN", "nn", R_nsgn },
  { "SIN", "nn", R_nsin }, { "SINH", "nn", R_nsinh }, { "SIZE", "x", 4 }, { "SPEEK", "nnn", R_speek }, { "SQR", "nn", R_nsqr }, { "STR$", "sn", R_sstr }, { "TAN", "nn", R_ntan }, { "TANH", "nn", R_ntanh },
  { "TIME$", "s", R_stime }, { "TRUNCATE", "nnn", R_ntrun }, { "UBOUND", "x", 3 }, { "UCASE$", "ss", R_supp }, { "USR", "nnn", R_usr }, { "VAL", "ns", R_nval }, { "VER$", "s", R_sver }, { "VERNUM", "c", 1 },
  { "WHITE", "c", 255 }, { "WORD$", "sn", R_sword }, { "YELLOW", "c", 219 },
};
static const Fn *fnf(void) {
  u8 l = 0, h = sizeof(fns) / sizeof(fns[0]), m; i16 c;
  while (l < h) { m = (l + h) >> 1; c = strcmp(tb, fns[m].n); if (!c) return &fns[m]; if (c < 0) h = m; else l = m + 1; }
  return 0;
}
/* ---- expressions */
static u8 bin(u8 pr);
static void lint(u16 v) { op_(0x21, v); by(0xAF); }     /* LD HL,v / XOR A */
static void lnum(u8 *v) { u8 i; if (!v[0]) lint(v[1] | (u16)v[2] << 8); else { call(R_nlit); for (i = 0; i < 6; i++) by(v[i]); } }
static void lvar(u16 a) { op_(0x2A, a + 1); op_(0x3A, a); by(0xB7); op_(0xC4, R_ldf); }
static void push(void) { by(0xE5); by(0xF5); }
#define TEST() (by(0xB4), by(0xB5))     /* OR H / OR L */
static void val(void) {                 /* the flags of a comparison -> a number */
  static const u16 t[6] = { R_beq, R_bne, R_blt, R_bge, R_bgt, R_ble };
  if (b->fl) { call(t[b->fl - 1]); b->fl = 0; }
}
static u8 bx_num(void) { u8 t = bx_expr(); if (t == E_STR) er(X_TYPE); return t == E_NUM; }
static u8 bx_str(void) { u8 t = bx_expr(); if (t == E_NUM) er(X_TYPE); b->usd = 1; return t == E_STR; }
static u8 par(cc *g) {                  /* the arguments g of a function in parentheses: the last one stays in the registers */
  need('(');
  for (; *g; g++) {
    if (*g == 's') bx_str(); else bx_num();
    if (g[1]) { if (*g == 's') by(0xE5); else push(); need(','); }
  }
  need(')'); return !b->err;
}
static u8 ref(Sym *s) {             /* the element of an array (the parenthesis is the word): its address (a text: at its longest length) */
  u8 n = 1;
  if (s->k != K_ARR) {
    if (s->np == 99 && s->k != K_ARR) { s->k = K_ARR; s->dim = 0; }     /* a REF parameter */
    else { er(X_ARR); return 0; }
  }
  slot(s); need('('); bx_num();
  if (skip(',')) { push(); bx_num(); n = 2; }
  need(')');
  if (s->dim && s->dim != n) er(X_DIM);
  op_(0x11, s->a); call(s->s ? (n == 2 ? R_aes2 : R_aes1) : n == 2 ? R_ael2 : R_ael1);
  return !b->err;
}
static u8 bx_args(Sym *f) {            /* the arguments of a function of the program and its call */
  u8 i; Sym *s;
  for (i = 0; i < f->np; i++) {
    char k = f->pk[i];
    if (!i) need('('); else need(',');
    if (k >= 'a') { if (k == 's') { bx_str(); call(R_sdup); } else bx_num(); }
    else {
      if (tk != T_ID) { er(X_ARGS); return 0; }
      s = symb(tb, 1); next();
      if (s->s != (k == 'S')) er(X_TYPE);
      if (s->k == K_FUN) er(X_ARGS);
      if (tk == '(') ref(s); else { if (!s->k) s->k = K_VAR; slot(s); op_(0x21, s->a); }
    }
    push();
  }
  if (f->np) need(')');
  if (f->a) call(f->a); else f->fix = jmp(0xCD, f->fix);
  b->usd = 1; return !b->err;
}
static u8 arr1(u8 w) {                  /* LBOUND, UBOUND, SIZE, MAXLEN of an array or a text */
  Sym *s; u8 d = 0;
  need('('); if (tk != T_ID) { er(X_SYN); return 0; }
  s = symb(tb, 1); next(); if (!s->k) s->k = K_VAR;
  if (w == 5) {
    if (!s->s) er(X_TYPE); slot(s);
    if (s->k == K_ARR) { op_(0x3A, s->a + 10); } else op_(0x3A, s->a);
    by(0x6F); by(0x26); by(0); by(0xAF); need(')'); return E_NUM;
  }
  if (s->np == 99 && s->k != K_ARR) s->k = K_ARR;
  if (s->k != K_ARR) { er(X_ARR); return 0; }
  slot(s);
  if (skip(',')) { if (tk == T_NUM && !b->nv[0] && b->nv[1] - 1 < 2) { d = b->nv[1]; next(); } else er(X_SYN); }
  need(')');
  op_(0x11, d == 2 ? s->a + 4 : s->a); call(w == 2 ? R_alb : w == 3 ? R_aub : R_asz);
  if (w == 4 && !d) { by(0xEB); op_(0x2A, s->a + 8); by(0xAF); by(0x47); call(R_nmul); }      /* all elements */
  return E_NUM;
}
static u8 fnx(u8 w) {
  static const u8 kinf[6] = { 0x7E, 0x99, 0x99, 0x99, 0x99, 0x99 }, kpi[6] = { 0x40, 0x54, 0x26, 0x59, 0x41, 0x31 };
  switch (w) {
  case 1: lnum((u8 *)kinf); return E_NUM;
  case 6: lnum((u8 *)kpi); return E_NUM;
  case 7:
    need('('); bx_str(); by(0xE5); need(','); bx_str();
    if (skip(',')) { by(0xE5); bx_num(); call(R_spos3); } else call(R_spos);
    need(')'); return E_NUM;
  case 8:
    if (tk == '(') { par("n"); call(R_rndn); } else call(R_rnd);
    return E_NUM;
  }
  return arr1(w);
}
static u8 slice(u8 x) {                 /* a text at HL and perhaps (from:to) */
  if (tk != '(') return E_STR;
  next(); by(0xE5); b->usd = 1;
  if (skip(':')) { bx_num(); call(R_sslt); }
  else {
    bx_num();
    if (skip(':')) { if (tk == ')') call(R_sslf); else { push(); bx_num(); call(R_ssln); } }
    else call(R_ssl1);
  }
  need(')'); return E_STR;
}
static u8 prim(void) {
  u8 t, i; Sym *s; const Fn *f; u8 v[6];
  switch (tk) {
  case T_NUM: memcpy(v, b->nv, 6); next(); lnum(v); return E_NUM;
  case T_STR: call(R_slit); by(b->tl); for (i = 0; i < b->tl; i++) by(b->sb[i]); next(); return E_STR;
  case '(': next(); t = bin(0); need(')'); return t;
  case '-':
    next(); if (tk == T_NUM && !b->nv[0]) { char *q = b->p; while (*q == ' ') q++; if (*q != '^') { u16 w = b->nv[1] | (u16)b->nv[2] << 8; next(); lint(-w); return E_NUM; } }
    t = bin(7); val(); if (t != E_NUM) er(X_TYPE); call(R_nneg); return E_NUM;
  case '+': next(); t = bin(7); if (t != E_NUM) er(X_TYPE); return t;
  case T_ID: break;
  default: er(X_SYN); return 0;
  }
  if (is("NOT")) { next(); t = bin(3); val(); if (t != E_NUM) er(X_TYPE); call(R_nnot); return E_NUM; }
  if (is("BNOT")) { next(); t = bin(6); val(); if (t != E_NUM) er(X_TYPE); call(R_nbnot); return E_NUM; }
  s = symb(tb, 0);
  if (!s && (f = fnf()) != 0) {
    cc *g = f->g; u16 a = f->a;
    next();
    if (*g == 'c') { lint(a); return E_NUM; }
    if (*g == 'x') return fnx((u8)a);
    if (g[1]) par(g + 1);
    call(a);
    if (*g == 's') { b->usd = 1; return slice(0); }
    return E_NUM;
  }
  if (!s) s = symb(tb, 1);
  next();
  if (s->k == K_FUN) {
    bx_args(s);
    if (s->s) return slice(0);
    call(R_fres); return E_NUM;
  }
  if (s->k == K_HAN) { er(X_NAME); return 0; }
  if (s->s) {
    if (s->k == K_ARR || (tk == '(' && s->np == 99 && s->k == K_ARR)) { ref(s); by(0x23); return slice(0); }
    s->k = K_VAR; slot(s); op_(0x21, s->a + 1); return slice(1);
  }
  if (tk == '(') { ref(s); call(R_ldn); return E_NUM; }
  if (s->k == K_ARR) { er(X_ARR); return 0; }
  if (!s->k) s->k = K_VAR; slot(s); lvar(s->a); return E_NUM;
}
/* the operators: 1 OR BOR, 2 AND BAND, 4 relations, 5 & + -, 6 * /, 8 ^. (3: NOT, 7: the sign) */
static u8 oper(void) {
  switch (tk) {
  case '=': case '<': case '>': case T_NE: case T_LE: case T_GE: return 4;
  case '+': case '-': case '&': return 5;
  case '*': case '/': return 6;
  case '^': return 8;
  case T_ID:
    if (is("OR") || is("BOR")) return 1;
    if (is("AND") || is("BAND")) return 2;
  }
  return 0;
}
static u8 simple(u8 pr, u8 *v) {        /* is the right side only a number (1: whole, 2) or a variable (3, v = its address) and nothing that binds stronger behind it? */
  char *q; Sym *s; u8 r; u16 a;
  if (tk == T_NUM) { memcpy(v, b->nv, 6); r = v[0] ? 2 : 1; }
  else if (tk == T_ID && tb[b->tl - 1] != '$') {
    s = symb(tb, 0); if (!s || s->k != K_VAR) return 0;
    slot(s); a = s->a; v[0] = (u8)a; v[1] = a >> 8; r = 3;
  } else return 0;
  for (q = b->p; *q == ' '; q++) ;
  if (*q == '(' || *q == '^' || (pr < 6 && (*q == '*' || *q == '/')) || (pr < 5 && (*q == '+' || *q == '-'))) return 0;
  return r;
}
#define J(op, ch) ch = jmp(op, ch)
static void jfalse(void) {              /* a jump when the condition is false */
  switch (b->fl) {
  case 0: TEST(); J(0xCA, b->cf); break;
  case 1: J(0xC2, b->cf); break;
  case 2: J(0xCA, b->cf); break;
  case 3: J(0xD2, b->cf); break;
  case 4: J(0xDA, b->cf); break;
  case 5: J(0xDA, b->cf); J(0xCA, b->cf); break;
  case 6: by(0x28); by(3); J(0xD2, b->cf);
  }
  b->fl = 0;
}
static void jtrue(void) {
  switch (b->fl) {
  case 0: TEST(); J(0xC2, b->ct); break;
  case 1: J(0xCA, b->ct); break;
  case 2: J(0xC2, b->ct); break;
  case 3: J(0xDA, b->ct); break;
  case 4: J(0xD2, b->ct); break;
  case 5: by(0x28); by(3); J(0xD2, b->ct); break;
  case 6: J(0xDA, b->ct); J(0xCA, b->ct);
  }
  b->fl = 0;
}
#define CND 128
static u8 bin(u8 pr) {                  /* everything that binds at least as strongly as pr. pr + 128: the condition of a statement: b->fl, ct, cf are left */
  static const u16 t2[] = { R_nadd, R_nsub, R_nmul, R_ndiv, R_npow, R_ncmp, R_nband, R_nbor }, tk1[] = { R_naddk, R_nsubk, R_nmulk, R_ndivk, 0, R_ncmpk, 0, 0 };
  u8 t, o, c = pr & CND, w, r, k; u8 v[6];
  pr &= 127;
  t = prim();
  while (!b->err && (o = oper()) != 0 && o >= pr) {
    w = tk; if (w == T_ID) w = tb[0] == 'B' ? (tb[1] == 'A' ? 1 : 2) : tb[0];
    if (w == 'A' || w == 'O') {         /* AND, OR: the right side only when it is needed */
      if (t != E_NUM) er(X_TYPE);
      next();
      if (c) {
        if (w == 'A') jfalse(); else { u16 f; jtrue(); f = b->cf; b->cf = 0; patch(f, b->pc); }
        t = bin(o + 1);
      } else {
        u16 e; val(); if (w == 'O') by(0x47); TEST(); if (w == 'O') by(0x78);        /* (A must stay the number) */
        e = jmp(w == 'A' ? 0xCA : 0xC2, 0); t = bin(o + 1); val(); patch(e, b->pc);
      }
      if (t != E_NUM) er(X_TYPE);
      continue;
    }
    val(); next();
    if (o == 4 && t == E_STR) {
      if (b->own && tk != T_STR) call(R_sdup);
      by(0xE5); if (bin(5) != E_STR) er(X_TYPE); by(0xD1); call(R_scmp);
      b->usd = 1; goto rel;
    }
    if (w == '&') {
      if (t != E_STR) er(X_TYPE);
      if (b->own && tk != T_STR) call(R_sdup); by(0xE5);
      if (bin(6) != E_STR) er(X_TYPE); by(0xD1); call(R_scat); b->usd = 1; continue;
    }
    if (t != E_NUM) er(X_TYPE);
    k = w == '+' ? 0 : w == '-' ? 1 : w == '*' ? 2 : w == '/' ? 3 : w == '^' ? 4 : w == 1 ? 6 : w == 2 ? 7 : 5;
    r = simple(o, v);
    if (r == 1 && tk1[k]) { next(); op_(0x11, v[1] | (u16)v[2] << 8); call(tk1[k]); }
    else if (r) {
      next(); by(0xEB); by(0x47);       /* EX DE,HL / LD B,A */
      if (r == 3) lvar(v[0] | (u16)v[1] << 8); else lnum(v);
      call(t2[k]);
    } else {
      push(); if (bin(o + 1) != E_NUM) er(X_TYPE); val(); by(0xC1); by(0xD1); call(t2[k]);
    }
    if (o != 4) continue;
  rel:
    b->fl = w == '=' ? 1 : w == T_NE ? 2 : w == '<' ? 3 : w == T_GE ? 4 : w == '>' ? 5 : 6;
    t = E_NUM;
  }
  return t;
}
static u8 bx_expr(void) { u8 t = bin(0); val(); return b->err ? 0 : t; }
static void bx_cond(void) {
  u16 t;
  b->ct = b->cf = 0; b->fl = 0;
  t = bin(CND); if (t != E_NUM) er(X_TYPE);
  jfalse(); t = b->ct; b->ct = 0; patch(t, b->pc);
}
/* the value goes to a variable; an array element: its address has been pushed */
static void bx_store(Sym *s) {
  if (s->k == K_ARR) { by(0xD1); call(s->s ? R_sstore : R_stn); return; }
  slot(s);
  if (s->s) { op_(0x11, s->a); call(R_sstore); return; }
  op_(0x32, s->a); op_(0x22, s->a + 1); by(0xB7); op_(0xC4, R_stf);
}
/* ---- the lines: number, address of the code (0xFFFF: the end). The index of a line, 0xFFFF = none */
static u16 bx_line(u16 n) {
  u16 l = 0, h = b->nl, m, w[2];
  while (l < h) { m = (l + h) >> 1; far_rd(b->lsg, m << 2, w, 4); if (w[1] == n) return m; if (w[1] < n) l = m + 1; else h = m; }
  return 0xFFFF;
}
/* the only door to this bank (a thunk in the core costs room). b comes with every call: this bank may have been loaded again */
u16 BANKED(bx)(Bc *c, u8 k, W_ x, W_ y) {
  b = c;
  switch (k) {
  case BX_NEXT: next(); break;
  case BX_KW: return kw((cc *)x);
  case BX_NEED: need((u8)x); break;
  case BX_BY: by((u8)x); break;
  case BX_WO: wo((u16)x); break;
  case BX_OP: op_((u8)x, (u16)y); break;
  case BX_PATCH: patch((u16)x, (u16)y); break;
  case BX_JMP: return jmp((u8)x, (u16)y);
  case BX_EXPR: return bx_expr();
  case BX_NUM: return bx_num();
  case BX_STR: return bx_str();
  case BX_COND: bx_cond(); break;
  case BX_SYM: b->sy = symb((cc *)x, (u8)y); return b->sy != 0;
  case BX_SLOT: slot((Sym *)x); break;
  case BX_ERR: er((u8)x); break;
  case BX_REF: return ref((Sym *)x);
  case BX_STORE: bx_store((Sym *)x); break;
  case BX_PUSH: push(); break;
  case BX_TEMP: return bx_temp((u8)x);
  case BX_ARGS: return bx_args((Sym *)x);
  case BX_FLUSH: bx_flush(); break;
  case BX_LINE: return bx_line((u16)x);
  case BX_LVAR: lvar((u16)x); break;
  case BX_LINT: lint((u16)x); break;
  case BX_NLIT: { u8 i; for (i = 0; i < 6; i++) by(b->nv[i]); break; }
  case BX_KNOWN: return fnf() != 0;
  }
  return 0;
}
