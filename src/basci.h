/* basc: what bascs.c and bascg.c both have (small functions instead of macros: much shorter) */
static u16 X(u8 i, W_ x, W_ y) { return bx(b, i, x, y); }
static void next(void) { X(BX_NEXT, 0, 0); }
static void need(u8 c) { X(BX_NEED, c, 0); }
static void er(u8 e) { X(BX_ERR, e, 0); }
static void by(u8 v) { X(BX_BY, v, 0); }
static void wo(u16 v) { X(BX_WO, v, 0); }
static void op_(u8 o, u16 v) { X(BX_OP, o, v); }
static void call(u16 a) { op_(0xCD, a); }
static void patch(u16 c, u16 v) { X(BX_PATCH, c, v); }
static void here(u16 c) { patch(c, b->pc); }
static u16 jmp(u8 o, u16 c) { return X(BX_JMP, o, c); }
static u8 expr(void) { return (u8)X(BX_EXPR, 0, 0); }
static void num(void) { X(BX_NUM, 0, 0); }
static void ncall(u16 a) { num(); call(a); }
static void str(void) { X(BX_STR, 0, 0); }
static void push(void) { X(BX_PUSH, 0, 0); }
static void npush(void) { num(); push(); }
static void lint(u16 v) { X(BX_LINT, v, 0); }
static void slot(Sym *s) { X(BX_SLOT, (W_)s, 0); }
static void store(Sym *s) { X(BX_STORE, (W_)s, 0); }
#define JP 0xC3
static Sym *symb(cc *n, u8 mk) { X(BX_SYM, (W_)n, mk); return b->sy; }        /* (n is never a constant of this bank) */
static u8 is(cc *w) { return b->tk == T_ID && !strcmp(b->tb, w); }
static u8 kw(cc *w) { if (!is(w)) return 0; next(); return 1; }
static u8 kwc(cc *w, u16 a) { if (!kw(w)) return 0; ncall(a); return 1; }     /* a word, a number, a function of the library */
static u8 noid(void) { if (b->tk == T_ID) return 0; er(X_SYN); return 1; }
static u8 skip(u8 c) { if (b->tk != c) return 0; next(); return 1; }
static u8 fini(void) { return b->tk == T_END || b->tk == ':' || is("ELSE"); }
static u8 phr(cc *w) {                  /* the words w from the present one on? They are passed */
  char *q = b->tp;
  if (b->tk != T_ID) return 0;
  for (; *w; w++) {
    if (*w == ' ') { if (*q != ' ') return 0; while (*q == ' ') q++; }
    else { if (up(*q) != *w) return 0; q++; }
  }
  if (isid(*q) || *q == '$') return 0;
  b->p = q; next(); return 1;
}
static u8 peek(void) { char *q = b->p; while (*q == ' ') q++; return *q; }      /* the character behind the word */
static void chc(u8 c) { b->ob = 1; if (c) { by(0x3E); by(c); } else by(0xAF); call(R_chset); }
static void chan(u8 c) {                /* #n: or the channel c */
  if (skip('#')) { b->ob = 1; ncall(R_chnum); if (b->tk != ':' ) { if (!fini()) need(','); } else next(); }
  else chc(c);
}
static void onoff(void) { if (kw("ON")) lint(0); else if (kw("OFF")) lint(255); else num(); }
static void esc(u8 c) { call(R_oesc); by(c); }
static void obyte(void) { num(); call(R_oby); }
static void sepa(void) { if (!kw("TO")) need(','); }
static void two(void) { npush(); sepa(); num(); }       /* two numbers, the first one is pushed */
