/* basc: the statements (see basc.h). The variable of this file is in the bank: it stays in the memory while a line is in work (banklk) */
#include "basc.h"
#ifndef HOST
extern u8 banklk;
#endif
static Bc *b;
#include "basci.h"
/* ---- hidden variables, locals of a DEF */
static void local(Sym *s, u8 ref) {
  Def *d = b->d; u8 i;
  if (!d) return;
  for (i = 0; i < d->n; i++) if (d->l[i] == s) return;
  if (d->n == 40) { er(X_BIG); return; }
  slot(s); d->l[d->n] = s; d->rf[d->n++] = ref;
}
static Sym *hidden(u8 s) {
  char n[4]; Sym *y;
  b->nh++; n[0] = 1 + (b->nh >> 7); n[1] = 1 + (b->nh & 127); n[2] = s ? '$' : 'n'; n[3] = 0;      /* (up to 8000 or so) */
  y = symb(n, 1); y->k = K_VAR; y->cap = 254; slot(y); local(y, 0); return y;
}
/* ---- blocks */
static Blk *open_(u8 t) {
  Blk *k;
  if (b->nb == NBLK) { er(X_DEEP); b->nb--; }
  k = &b->b[b->nb++]; memset(k, 0, sizeof(Blk)); k->t = t; k->ln = b->lno; return k;
}
static Blk *top_(u8 t) {                /* the innermost block, of the kind t */
  if (!b->nb || b->b[b->nb - 1].t != t) { er(X_BLOCK); return 0; }
  return &b->b[b->nb - 1];
}
static void cond(void) { X(BX_COND, 0, 0); if (b->usd) call(R_srst); b->usd = 0; }  /* (the flags are not needed any more) */
static void unwhen(u8 from) { while (from < b->nb) if (b->b[from++].t == 'W') call(R_whof); }  /* a jump out of WHEN blocks */
/* ---- lines */
static void lref(u8 op, u16 i) {        /* the address of the line i (index), op = 0: only the word */
  u16 w[2]; far_rd(b->lsg, i << 2, w, 4);
  if (op) by(op);
  if (i < b->li) wo(w[0]); else { u16 c = w[0]; w[0] = b->pc; wo(c); far_wr(b->lsg, i << 2, w, 4); }
}
static u16 lnr(void) {                  /* a line number of the source: its index */
  u16 i;
  if (b->tk != T_NUM || b->nv[0]) { er(X_SYN); return 0; }
  i = X(BX_LINE, b->nv[1] | (u16)b->nv[2] << 8, 0);
  if (i == 0xFFFF) { b->bad = b->nv[1] | (u16)b->nv[2] << 8; er(X_LINE); return 0; }
  next(); return i;
}
static void goto_(void) { u16 i = lnr(); if (i < b->li) call(R_srst); lref(JP, i); }
/* ---- the parts of the statements */
static Sym *target(void) {              /* a variable that gets a value: the address of an array element is pushed */
  Sym *s;
  if (b->tk != T_ID) { er(X_SYN); return 0; }
  s = symb(b->tb, 1); next();
  if (s->k == K_FUN) {                  /* the result of the DEF */
    if (!b->d || b->d->f != s) { er(X_NAME); return 0; }
    return b->d->r;
  }
  if (s->k == K_HAN) { er(X_NAME); return 0; }
  if (b->tk == '(') { X(BX_REF, (W_)s, 0); by(0xE5); }
  else { if (s->k == K_ARR) er(X_ARR); if (!s->k) s->k = K_VAR; }
  return b->err ? 0 : s;
}
static void fetch(Sym *s, u16 n, u16 t) { if (!s) return; call(s->s ? t : n); if (s->s) b->usd = 1; store(s); }
static void let(void) {
  Sym *s[8], *m; u8 n = 0, i;
  do { if (n == 8) { er(X_BIG); return; } if (!(s[n++] = target())) return; } while (skip(','));
  need('=');
  for (i = 1; i < n; i++) if (s[i]->s != s[0]->s) er(X_TYPE);
  if (s[0]->s) str(); else num();
  if (n == 1 || b->err) { store(s[0]); return; }
  if (!b->mt) { Def *d = b->d; b->d = 0; b->mt = hidden(0); b->d = d; } m = b->mt;
  if (s[0]->s) op_(0x22, m->a); else store(m);
  while (n) { if (s[0]->s) op_(0x2A, m->a); else X(BX_LVAR, m->a, 0); store(s[--n]); }
}
static void print(void) {
  u8 nlf = 1, us = 0, t;
  chan(0);
  for (;;) {
    if (kw("AT")) { two(); call(R_prat); if (b->tk == ':' || b->tk == ',') next(); }
    else if (kw("USING")) { str(); call(R_usb); need(':'); us = 1; }
    else break;
  }
  while (!fini()) {
    if (skip(',')) { if (!us) call(R_prcom); nlf = 0; continue; }
    if (skip(';')) { nlf = 0; continue; }
    nlf = 1;
    if (is("TAB")) { next(); need('('); num(); need(')'); call(R_prtab); continue; }
    t = expr(); if (!t) return;
    if (t == E_STR) b->usd = 1;
    call(t == E_STR ? (us ? R_uss : R_prstr) : us ? R_usnu : R_prnum);
  }
  if (us) call(R_use);
  if (nlf) call(R_prnl);
}
static void stmt(void);
static void missing(u16 *e) {           /* IF MISSING statement: the carry says it */
  u16 j;
  next(); if (!kw("MISSING")) er(X_SYN);
  j = jmp(0xD2, 0); if (b->tk == T_NUM) goto_(); else stmt(); *e = jmp(JP, 0); here(j); need(':');
}
static void input(u8 line) {
  u8 pr = 0, rd = 0; u16 e = 0; Sym *s;
  chan(0);
  for (;;) {
    if (kw("AT")) { two(); call(R_prat); }
    else if (kw("PROMPT")) { str(); by(0xE5); pr = 1; }
    else if (is("IF")) { if (pr) by(0xE1); call(pr ? R_inmp : R_inpm); rd = 1; missing(&e); break; }
    else break;
    if (b->tk == ':') { next(); if (!is("IF") && !is("PROMPT") && !is("AT")) break; } else need(',');
  }
  if (!rd) { if (pr) by(0xE1); call(pr ? R_inpb : R_inpq); }
  do { s = target(); if (s && line && !s->s) er(X_TYPE); fetch(s, R_inn, line ? R_inl : R_ins); } while (skip(','));
  here(e);
}
static void read_(void) {
  u16 e = 0;
  if (is("IF")) { call(R_rdm); missing(&e); }
  do fetch(target(), R_rdn, R_rds); while (skip(','));
  here(e);
}
static u8 other(char *p, char *q) {    /* something else than digits (a - at the beginning) in p ... q? */
  if (*p == '-') p++;
  if (p == q) return 1;
  while (q > p && q[-1] == ' ') q--;
  for (; p < q; p++) if (!isdg(*p)) return 1;
  return 0;
}
static void data(void) {                /* JP over; items; 3, the next DATA */
  u16 j = jmp(JP, 0); char *p, *q; u8 n;
  here(b->dat); if (!b->dt0) b->dt0 = b->pc;
  p = b->tp; b->tk = T_END;
  for (;;) {
    while (*p == ' ') p++;
    if (*p == '"') {
      b->p = p; next(); if (b->err) return;
      by(2); by(b->tl); for (n = 0; n < b->tl; n++) by(b->sb[n]);
      p = b->p; while (*p == ' ') p++;
      if (*p && *p != ',') { er(X_SYN); return; }
    } else {
      for (q = p; *q && *q != ','; q++) ;
      n = 0;
      if ((isdg(*p) && (*p != '0' || !isdg(p[1])) || *p == '-') && !other(p, q)) {        /* only what STR$ would write in the same way; the others stay texts */
        char c = *q; u8 m = *p == '-';
        *q = 0; b->p = isdg(*p) || *p == '.' ? p : p + 1; next(); *q = c;
        if (b->tk == T_NUM && !b->err) {
          char *r = b->p; while (*r == ' ') r++;
          if (r == q) {
            n = 1;
            if (m) { if (b->nv[0]) b->nv[0] |= 0x80; else { u16 w = -(b->nv[1] | (u16)b->nv[2] << 8); b->nv[1] = (u8)w; b->nv[2] = w >> 8; } }
            by(1); X(BX_NLIT, 0, 0);
          }
        }
      }
      if (!n) { char *r = q; while (r > p && r[-1] == ' ') r--; by(2); by(n = (u8)(r - p)); for (; p < r; p++) by(*p); }
      p = q;
    }
    if (*p != ',') break; p++;
  }
  by(3); b->dat = b->pc; wo(0); here(j); b->p = p; b->tk = T_END;
}
static void restore(void) {
  if (fini()) call(R_drst);
  else {
    u16 i = lnr();
    while (i < b->nl && !(b->dl[i >> 3] & 1 << (i & 7))) i++;
    if (i >= b->nl) { er(X_LINE); return; }
    lref(0x21, i); call(R_drsl);
  }
}
static void on_(void) {
  char *q; u8 n = 1;
  num();
  if (kw("GOTO")) call(R_ongo); else if (kw("GOSUB")) call(R_ongs); else { er(X_SYN); return; }
  for (q = b->tp; *q && *q != ':' && *q != '!'; q++) if (*q == ',') n++;
  by(n); while (n--) { lref(0, lnr()); if (n) need(','); }
}
/* ---- DEF */
static void defend(void) {
  Def *d = b->d; u8 i; Sym *s;
  op_(JP, R_fexi);
  local(d->r, 0);
  here(d->fx);
  by(d->np); by(d->r->s); wo(d->r->a);
  for (i = 0; i < d->n; i++) { s = d->l[i]; by((s->k == K_ARR ? 2 : s->s) | d->rf[i]); wo(s->a); by(s->cap); }
  by(255); xf(d); b->d = 0;
}
static void def(void) {
  Sym *f, *s; char n[NAMEL + 3]; u16 j; Def *d; u8 r;
  if (noid()) return;
  f = symb(b->tb, 1);
  if (b->d || f->k != K_FUN) { er(X_BLOCK); return; }
  if (f->a) { er(X_DUP); return; }
  n[0] = '='; strcpy(n + 1, b->tb); s = symb(n, 1); s->k = K_VAR; slot(s);
  j = jmp(JP, 0); f->a = b->pc; here(f->fix);
  d = b->d = xm(sizeof(Def)); memset(d, 0, sizeof(Def)); d->f = f; d->r = s;
  call(R_fent); d->fx = b->pc; wo(0);
  next();
  if (skip('(')) {
    do {
      r = kw("REF") ? 0x80 : 0;
      if (noid()) return;
      s = symb(b->tb, 1); next();
      if (b->tk == '(') { while (b->tk && b->tk != ')') next(); need(')'); if (r) s->k = K_ARR; }      /* (REF A() too) */
      if (!r && s->k == K_ARR) er(X_ARR);
      if (!s->k && (!r || s->s)) s->k = K_VAR;
      local(s, r); d->np++;
    } while (skip(','));
    need(')');
  }
  if (skip('=')) { if (d->r->s) str(); else num(); store(d->r); defend(); here(j); }
  else open_('E')->x = j;
}
static void dimen(u8 k) {               /* DIM, NUMERIC, STRING: the first pass has read the lengths */
  Sym *s; u8 n;
  if (skip('*')) next();
  do {
    if (noid()) return;
    s = symb(b->tb, 1); next();
    if (s->k == K_FUN || s->k == K_HAN) { er(X_NAME); return; }
    if (k && s->s != k - 1) er(X_TYPE);
    if (skip('(')) {
      slot(s); local(s, 0); n = 0;
      do {
        n++;
        num();
        if (kw("TO")) { push(); num(); }
        else { by(0x47); by(0xEB); lint(0); push(); by(0x78); by(0xEB); }     /* (the lowest one is 0) */
        push();
      } while (skip(','));
      need(')'); if (n > 2) er(X_DIM);
      call(R_dim); wo(s->a); by(n); by(s->s ? s->cap : 0);
    } else { if (!s->k) s->k = K_VAR; if (s->k == K_ARR) er(X_ARR); slot(s); local(s, 0); }
    if (skip('*')) next();
  } while (skip(','));
}
/* ---- loops, conditions */
static void for_(void) {
  Blk *k; Sym *s, *l, *t;
  k = open_('F');
  if (noid()) return;
  s = symb(b->tb, 1); next(); if (s->s || s->k > K_VAR) { er(X_TYPE); return; } s->k = K_VAR; slot(s);
  t = hidden(0); l = hidden(0);         /* (the step stands behind the limit) */
  need('='); npush(); if (!kw("TO")) er(X_SYN); num(); store(l);
  k->s = s; k->l = l;
  if (kw("STEP")) { num(); store(t); k->f = 1; }
  by(0xF1); by(0xE1); store(s);
  op_(0x21, s->a); op_(0x11, l->a); call(k->f ? R_ftss : R_fts1); k->x = jmp(0xDA, 0); k->a = b->pc; call(R_srst);
}
static void next_(void) {
  Blk *k = top_('F'); if (!k) return;
  if (!k->l) { b->tk = T_END; b->nb--; return; }      /* (its FOR was wrong) */
  if (b->tk == T_ID && !fini()) { if (symb(b->tb, 1) != k->s) er(X_BLOCK); next(); }
  op_(0x21, k->s->a); op_(0x11, k->l->a); call(k->f ? R_nxts : R_nxt1); op_(0xD2, k->a); here(k->x); b->nb--;
}
static void do_(void) {
  Blk *k = open_('D'); k->a = b->pc; call(R_srst);
  if (kw("WHILE")) { cond(); k->x = b->cf; }
  else if (kw("UNTIL")) { cond(); k->x = jmp(JP, 0); here(b->cf); }
}
static void loop(void) {
  Blk *k = top_('D'); if (!k) return;
  if (kw("WHILE")) { cond(); op_(JP, k->a); here(b->cf); }
  else if (kw("UNTIL")) { cond(); patch(b->cf, k->a); }
  else op_(JP, k->a);
  here(k->x); b->nb--;
}
static void stmts(u8 one) {             /* one: up to ELSE */
  for (;;) {
    if (one && is("ELSE")) return;
    stmt();
    if (b->tk != ':') return;
    next();
  }
}
static void branch(void) { if (b->tk == T_NUM) goto_(); else stmts(1); }
static void if_(void) {
  u16 x; u8 n; char *q;
  cond(); if (!kw("THEN")) er(X_SYN);
  if (b->err) {                         /* a wrong condition: is it the beginning of a block? */
    q = b->ln + strlen(b->ln); while (q > b->ln && q[-1] == ' ') q--;
    if (q - b->ln < 5 || up(q[-1]) != 'N' || up(q[-2]) != 'E' || up(q[-3]) != 'H') return;
  }
  x = b->cf;
  if (b->tk == T_END) { open_('I')->y = x; return; }
  n = b->nb; branch();
  if (b->nb != n) er(X_BLOCK);
  if (b->tk == ':') { next(); if (!is("ELSE")) er(X_SYN); }
  if (kw("ELSE")) { u16 y = jmp(JP, 0); here(x); branch(); if (b->nb != n) er(X_BLOCK); here(y); }
  else here(x);
}
static void else_(void) {
  Blk *k = top_('I'); if (!k || k->f) { er(X_BLOCK); return; }
  k->x = jmp(JP, k->x); here(k->y); k->y = 0;
  if (kw("IF")) { cond(); if (!kw("THEN")) er(X_SYN); k->y = b->cf; } else k->f = 1;
  if (b->tk == ':') next();
  if (b->tk != T_END) stmts(0);
}
static void select(void) {
  Blk *k; u8 t; Sym *s;
  k = open_('S'); if (!kw("CASE")) er(X_SYN);
  t = expr(); if (!t) return;
  s = hidden(t == E_STR); store(s); k->s = s; if (t == E_STR) b->usd = 1;
  k->f = 1; k->y = jmp(JP, 0);         /* (CONTINUE after an error in this line comes to the first CASE: behind the END SELECT) */
}
static void slotcmp(Sym *s, u8 v) {     /* the value of the SELECT against an expression */
  if (s->s) { op_(0x21, s->a + 1); by(0xE5); str(); by(0xD1); call(R_scmp); return; }
  X(BX_LVAR, s->a, 0);
  if (b->tk == T_NUM && !b->nv[0] && (v = peek(), !v || v == ',' || v == ':')) { op_(0x11, b->nv[1] | (u16)b->nv[2] << 8); next(); call(R_ncmpk); return; }
  push(); num(); by(0xC1); by(0xD1); call(R_ncmp);
}
static void case_(void) {
  Blk *k = top_('S'); u16 t = 0, j; u8 r;
  if (!k || k->f == 2) { er(X_BLOCK); return; }
  if (!k->s) { b->tk = T_END; return; }
  if (k->f) k->x = jmp(JP, k->x);
  here(k->y); k->y = 0; k->f = 1;
  if (kw("ELSE")) k->f = 2;
  else {
    do {
      kw("IS"); r = b->tk;
      if (r == '=' || r == '<' || r == '>' || r >= T_NE && r <= T_GE) next(); else r = 0;
      slotcmp(k->s, 0);
      switch (r) {
      case T_NE: t = jmp(0xC2, t); break;
      case '<': t = jmp(0xDA, t); break;
      case T_GE: t = jmp(0xD2, t); break;
      case T_LE: t = jmp(0xDA, t); t = jmp(0xCA, t); break;
      case '>': by(0x28); by(3); t = jmp(0xD2, t); break;
      case 0:
        if (kw("TO")) { j = jmp(0xDA, 0); slotcmp(k->s, 0); t = jmp(0xDA, t); t = jmp(0xCA, t); here(j); break; }
      default: t = jmp(0xCA, t);
      }
    } while (skip(','));
    k->y = jmp(JP, 0); here(t);
  }
  if (b->tk == ':') next();
  if (b->tk != T_END) stmts(0);
}
static void end_(void) {
  Blk *k;
  if (fini()) { op_(JP, R_pend); return; }
  if (kw("IF")) { if ((k = top_('I')) != 0) { here(k->y); here(k->x); b->nb--; } }
  else if (kw("DEF")) { if ((k = top_('E')) != 0) { here(k->y); defend(); here(k->x); b->nb--; } }
  else if (kw("SELECT")) { if ((k = top_('S')) != 0) { here(k->y); here(k->x); b->nb--; } }
  else if (kw("WHEN")) { if ((k = top_('W')) != 0) { call(R_whof); here(k->x); b->nb--; } }
  else if (kw("HANDLER")) { if ((k = top_('H')) != 0) { op_(JP, R_hend); here(k->x); b->nb--; } }
  else er(X_SYN);
}
static void exit_(void) {
  u8 t = is("FOR") ? 'F' : is("DO") ? 'D' : is("DEF") ? 'E' : is("IF") ? 'I' : is("SELECT") ? 'S' : is("HANDLER") ? 'H' : is("WHEN") ? 'W' : 0, i = b->nb;
  Blk *k;
  if (!t) { er(X_SYN); return; }
  next();
  for (;;) {
    if (!i) { er(X_BLOCK); return; }
    k = &b->b[--i]; if (k->t == t) break;
    if (k->t == 'E' || k->t == 'H') { er(X_BLOCK); return; }
  }
  if (t == 'H') { op_(JP, R_hexi); return; }
  unwhen(t == 'W' ? i : i + 1);
  if (t == 'E') k->y = jmp(JP, k->y); else k->x = jmp(JP, k->x);
}
static void when(void) {
  Blk *k; Sym *s;
  if (!phr("EXCEPTION USE") || b->tk != T_ID) { er(X_SYN); return; }
  s = symb(b->tb, 1); next(); if (s->k != K_HAN) { er(X_NAME); return; }
  k = open_('W'); call(R_whon);
  if (s->a) wo(s->a); else { u16 c = s->fix; s->fix = b->pc; wo(c); }
  k->x = b->pc; wo(0);
}
static void handler(void) {
  Blk *k; Sym *s;
  if (noid()) return;
  s = symb(b->tb, 1); next(); if (s->a) er(X_DUP);
  k = open_('H'); k->x = jmp(JP, 0); s->a = b->pc; here(s->fix);
}
static void ask(u8 t) {                 /* t: TOGGLE */
  u8 v; Sym *s = 0;
  b = bg(b, BG_VAR); v = b->var;
  if (!v) { num(); call(R_tobc); by(0xC5); if (!t) skip(','); }
  if (!t) { s = target(); if (s && s->s) er(X_TYPE); if (s && s->k == K_ARR && !v) { by(0xE1); by(0xC1); by(0xE5); v = 1; } else if (!v) by(0xC1); else { by(0x0E); by(v); } }
  else if (v) { by(0x0E); by(v); } else by(0xC1);
  call(t ? R_vtog : R_vask); if (s) store(s);
}
/* ---- the statements */
enum { S_LET, S_PRINT, S_IF, S_FOR, S_NEXT, S_GOTO, S_GOSUB, S_RETURN, S_DO, S_LOOP, S_END, S_REM, S_ELSE, S_CALL, S_DEF, S_DIM, S_NUMERIC, S_STRING, S_READ, S_DATA, S_RESTORE, S_INPUT, S_LINE, S_GET,
  S_SELECT, S_CASE, S_EXIT, S_ON, S_WHEN, S_HANDLER, S_RETRY, S_CONT, S_CAUSE, S_SET, S_ASK, S_TOGGLE, S_PLOT, S_SOUND, S_ENV, S_CLEAR, S_DISPLAY, S_GRAPH, S_TEXT, S_PING, S_LOOK, S_OPEN, S_CLOSE,
  S_POKE, S_SPOKE, S_OUT, S_ALLOC, S_CODE, S_WAIT, S_RAND, S_STOP, S_RUN, S_OPTION, S_PROG, S_SCROLL, S_CHAIN, S_N };
static cc stn[] = "LET\0PRINT\0IF\0FOR\0NEXT\0GOTO\0GOSUB\0RETURN\0DO\0LOOP\0END\0REM\0ELSE\0CALL\0DEF\0DIM\0NUMERIC\0STRING\0READ\0DATA\0RESTORE\0INPUT\0LINE\0GET\0"
  "SELECT\0CASE\0EXIT\0ON\0WHEN\0HANDLER\0RETRY\0CONTINUE\0CAUSE\0SET\0ASK\0TOGGLE\0PLOT\0SOUND\0ENVELOPE\0CLEAR\0DISPLAY\0GRAPHICS\0TEXT\0PING\0LOOK\0OPEN\0CLOSE\0"
  "POKE\0SPOKE\0OUT\0ALLOCATE\0CODE\0WAIT\0RANDOMIZE\0STOP\0RUN\0OPTION\0PROGRAM\0SCROLL\0CHAIN\0";
static u8 stw(void) {                   /* which one is it? */
  cc *w = stn, *q; u8 i;
  for (i = 0; i < S_N; i++) {
    for (q = b->tb; *q && *q == *w; q++, w++) ;
    if (!*q && !*w) return i;
    while (*w) w++; w++;
  }
  return S_N;
}
static void chain(void) {               /* CHAIN "name" (values), RUN "name" (values): name.com */
  u16 m = 0; u8 n = 0, t;
  str(); by(0xE5);
  if (skip('(')) {
    do {
      if (n == 15) { er(X_BIG); return; }
      t = expr(); if (!t) return;
      m <<= 1; if (t == E_STR) { m |= 1; b->usd = 1; call(R_chks); }
      by(0xE5); by(0xF5); n++;
    } while (skip(','));
    need(')');
  }
  if (n) { op_(0x21, n * 4); by(0x39); by(0x7E); by(0x23); by(0x66); by(0x6F); }      /* LD HL,4n / ADD HL,SP / the name */
  else by(0xE1);
  by(0x0E); by(n); op_(0x11, m); call(R_chgo);
}
static void stmt(void) {
  u8 k, c; Sym *s; u16 i; char *t0 = b->tp;
  if (b->tk == T_END || b->tk == ':') return;
  if (noid()) return;
  c = peek(); k = c == '=' ? S_LET : stw();
  if (k == S_N) {
    s = symb(b->tb, 0);
    if (s && s->k == K_FUN) k = S_CALL; else if (c == '(' || c == ',') k = S_LET; else { er(X_STAT); return; }
  } else if (k || c != '=') next();
  switch (k) {
  case S_LET: let(); break;
  case S_PRINT: print(); break;
  case S_IF: if_(); break;
  case S_FOR: for_(); break;
  case S_NEXT: next_(); break;
  case S_GOTO: goto_(); break;
  case S_GOSUB: i = lnr(); lref(0xCD, i); break;
  case S_RETURN: by(0xC9); break;
  case S_DO: do_(); break;
  case S_LOOP: loop(); break;
  case S_END: end_(); break;
  case S_REM: b->tk = T_END; break;
  case S_PROG:                          /* PROGRAM "name" (variables) */
    if (b->tk == T_STR) next();
    if (skip('(')) { do fetch(target(), R_prgn, R_prgs); while (skip(',')); need(')'); }
    b->tk = T_END; break;
  case S_ELSE: else_(); break;
  case S_CALL:
    if (b->tk != T_ID) { er(X_SYN); break; }
    s = symb(b->tb, 0);
    if (s && s->k == K_FUN) { next(); X(BX_ARGS, (W_)s, 0); } else expr();
    break;
  case S_DEF: def(); break;
  case S_DIM: dimen(0); break;
  case S_NUMERIC: dimen(1); break;
  case S_STRING: dimen(2); break;
  case S_READ: read_(); break;
  case S_DATA: data(); break;
  case S_RESTORE: restore(); break;
  case S_INPUT: input(0); break;
  case S_LINE: if (kw("INPUT")) input(1); else er(X_SYN); break;
  case S_GET:
    if (skip('#')) { s = 0; num(); by(0xF5); by(0xE5); need(':'); s = target(); if (s && s->k == K_ARR) { by(0xE1); by(0xD1); by(0xF1); by(0xE5); by(0xEB); } else { by(0xE1); by(0xF1); } fetch(s, 0, R_getc); }
    else { s = target(); fetch(s, 0, R_getk); }
    if (s && !s->s) er(X_TYPE);
    break;
  case S_SELECT: select(); break;
  case S_CASE: case_(); break;
  case S_EXIT: exit_(); break;
  case S_ON: on_(); break;
  case S_WHEN: when(); break;
  case S_HANDLER: handler(); break;
  case S_RETRY: op_(JP, R_hret); break;
  case S_CONT: op_(JP, R_hcon); break;
  case S_CAUSE: kw("EXCEPTION"); ncall(R_ncause); break;
  case S_SET: b = bg(b, BG_SET); break;
  case S_ASK: ask(0); break;
  case S_TOGGLE: ask(1); break;
  case S_PLOT: b = bg(b, BG_PLOT); break;
  case S_SOUND: b = bg(b, BG_SOUND); break;
  case S_ENV: b = bg(b, BG_ENV); break;
  case S_CLEAR: b = bg(b, BG_CLEAR); break;
  case S_DISPLAY: b = bg(b, BG_DISP); break;
  case S_GRAPH: b = bg(b, BG_GRAPH); break;
  case S_TEXT: if (fini()) lint(40); else ncall(R_text); break;
  case S_PING: call(R_ping); break;
  case S_LOOK: chan(101); if (kw("AT")) { esc('s'); two(); call(R_plxy); need(':'); } fetch(target(), R_look, 0); break;
  case S_OPEN: need('#'); npush(); need(':'); str(); kw("ACCESS"); c = 1; if (kw("OUTPUT")) c = 2; else kw("INPUT"); by(0x0E); by(c); call(R_open); break;
  case S_CLOSE: need('#'); ncall(R_close); break;
  case S_POKE: two(); call(R_poke); break;
  case S_OUT: two(); call(R_out); break;
  case S_SPOKE: npush(); need(','); two(); call(R_spoke); break;
  case S_ALLOC: ncall(R_alloc); break;
  case S_CODE:
    s = 0; if (peek() == '=' && b->tk == T_ID) { s = target(); next(); } else skip('=');
    str(); call(R_code); if (s) store(s); break;
  case S_WAIT: kw("DELAY"); ncall(R_wdly); break;
  case S_RAND: call(R_rndz); break;
  case S_STOP: call(R_pstop); break;
  case S_RUN: if (fini()) op_(JP, R_rerun); else chain(); break;
  case S_CHAIN: chain(); break;
  case S_OPTION:
    if (phr("ANGLE DEGREES")) by(0x3E), by(1); else if (phr("ANGLE RADIANS")) by(0xAF); else { er(X_STAT); break; }
    op_(0x32, V_opdg); break;
  case S_SCROLL: b->p = t0; next(); b = bg(b, BG_SCROLL);
  }
  if (b->ob) { b->ob = 0; if (k != S_INPUT && k != S_LINE && k != S_GET) call(R_flsh); }
  if (b->usd) { call(R_srst); b->usd = 0; }
}
/* ---- a line: its number; 0 = there is nothing in it */
static u8 head(void) {
  char *p = b->ln; u16 n = 0;
  while (*p == ' ') p++;
  if (!*p) return 0;
  if (isdg(*p)) { while (isdg(*p)) { if (n > 3275) { n = 0; break; } n = n * 10 + (*p++ - '0'); } while (isdg(*p)) p++; }
  else n = b->lno + 1;                  /* (a line without a number) */
  if (n <= b->lno) { b->lno = n; er(X_ORDER); b->err = X_ORDER; }
  b->lno = n; b->p = p; return 1;
}
/* the first pass: line numbers, names of the functions, arrays, longest lengths */
static void prename(u8 dim) {
  Sym *s; u8 n = 132, l = 0, c;
  if (skip('*') && b->tk == T_NUM) { n = b->nv[1]; next(); }
  while (b->tk == T_ID && !b->err) {
    s = symb(b->tb, 1); next();
    if (s->s) s->cap = n;
    if (b->tk == '(') {
      c = 1;
      do { if (b->tk == '(') l++; else if (b->tk == ')') l--; else if (b->tk == ',' && l == 1) c++; next(); } while (l && b->tk);
      if (s->k == K_FUN) { er(X_DUP); return; }
      s->k = K_ARR; s->dim = c;
    }
    if (skip('*') && b->tk == T_NUM) { s->cap = b->nv[1]; if (b->nv[0] || b->nv[2] || b->nv[1] > 254) er(X_LEN); next(); }
    if (!skip(',')) break;
  }
  if (n > 254) er(X_LEN);
}
static void predef(void) {
  Sym *f, *s; char k[42]; u8 n = 0, r;
  if (b->tk != T_ID) return;
  f = symb(b->tb, 1); if (f->k) { er(X_DUP); return; }
  f->k = K_FUN; next(); b->own = 1;
  if (skip('(')) {
    do {
      r = kw("REF"); if (noid()) return;
      s = symb(b->tb, 1); if (r) s->np = 99;
      if (n == 30) { er(X_BIG); return; }
      k[n++] = s->s ? (r ? 'S' : 's') : r ? 'N' : 'n'; next();
      if (b->tk == '(') { while (b->tk && b->tk != ')') next(); next(); if (r) s->k = K_ARR; }
    } while (skip(','));
  }
  k[n] = 0; f->np = n; f->pk = sdup(k);
}
static void pre(void) {
  u16 w[2]; u8 st = 1;
  if (!head()) return;
  if (b->nl == 4000) { er(X_BIG); return; }
  w[0] = 0; w[1] = b->lno; far_wr(b->lsg, b->nl << 2, w, 4); b->nl++;
  next();
  while (b->tk) {
    if (st && b->tk == T_ID && peek() != '=') {
      st = 0;
      switch (stw()) {
      case S_REM: case S_PROG: return;
      case S_DATA: b->dl[(b->nl - 1) >> 3] |= 1 << ((b->nl - 1) & 7); return;
      case S_DEF: next(); predef(); continue;
      case S_DIM: case S_NUMERIC: case S_STRING: next(); prename(0); continue;
      case S_HANDLER: next(); b->hnd = 1; if (b->tk == T_ID) symb(b->tb, 1)->k = K_HAN; continue;
      case S_ELSE: st = 1;
      }
    } else st = b->tk == ':' || is("THEN") || is("ELSE");
    next();
  }
}
static void line(void) {
  u16 w[2]; u8 i, h = 0;
  if (!head()) return;
  far_rd(b->lsg, b->li << 2, w, 4); here(w[0]); w[0] = b->pc; far_wr(b->lsg, b->li << 2, w, 4); b->li++;
  next(); if (b->tk == T_END && !b->err) return;
  for (i = 0; i < b->nb; i++) if (b->b[i].t == 'H') h = 1;
  if (b->hnd && !h && !is("DATA")) { by(0xED); op_(0x73, V_stsp); }
  stmts(0);
  if (b->tk != T_END) er(X_SYN);
}
static void finish(void) {
  u16 i, w[2], t; Sym *s;
  if (b->nb) { b->lno = b->b[b->nb - 1].ln; er(X_OPEN); return; }
  t = b->pc; op_(JP, R_pend);
  if (!b->dt0) b->dt0 = b->pc; here(b->dat); by(0);
  b->ltab = b->pc;
  for (i = 0; i < b->nl; i++) { far_rd(b->lsg, i << 2, w, 4); wo(w[0]); wo(w[1]); }
  wo(t); wo(0); wo(b->ltab); wo(0xFFFF); wo(0xFFFF); wo(0xFFFF);
  b->stab = b->pc;
  for (i = 0; i < HSH; i++) for (s = b->hs[i]; s; s = s->nx) {
    if (s->k == K_FUN && !s->a) { b->bad = 0; er(X_FUN); }
    if (s->s && s->k == K_VAR && s->a) { wo(s->a); by(s->cap); }
  }
  wo(0); X(BX_FLUSH, 0, 0);
  if (b->pc > b->vtop - 1500) er(X_BIG);
}
void BANKED(bs)(Bc *c, u8 k) {
#ifndef HOST
  banklk = B53;
#endif
  b = c;
  if (k == BS_PRE) { pre(); if (b->err == X_QUOTE || b->err == X_NUM || b->err == X_LONG || b->err == X_SYN) b->err = 0; }      /* (the second pass finds these) */
  else if (k == BS_LINE) line(); else finish();
#ifndef HOST
  banklk = 0;
#endif
}
