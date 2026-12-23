/* awk: the lexer and the parser */
#include "awk.h"
N *ak_rules; Sym *ak_syms, *ak_nf;
#ifdef HOST
#define AL(n) ((n) + 7 & ~7)
#else
#define AL(n) (n)
#endif
static struct Chunk { struct Chunk *next; char m[]; } *chunks; static u16 left; static char *mem;
static Fun *funs; static N *locals;
static cc *p; static u8 tok, tv, nogt, bad, line; static char *ts;      /* the token, its value, its text */
enum { T_EOF = 0, K_NUM = 128, K_STR, K_NAME, K_FN, K_BI, K_AND, K_OR, K_INC, K_DEC, K_REL, K_NM, K_APP, K_ASG,
  K_BEGIN, K_END, K_FUNC, K_IF, K_ELSE, K_WHILE, K_FOR, K_DO, K_BREAK, K_CONT, K_NEXT, K_EXIT, K_RET, K_DEL, K_IN, K_GETL, K_PRINT, K_PRINTF };
static cc *const kw[] = { "BEGIN", "END", "function", "if", "else", "while", "for", "do", "break", "continue", "next", "exit", "return",
  "delete", "in", "getline", "print", "printf", 0 };
static cc *const bn[] = { "length", "substr", "index", "split", "sub", "gsub", "match", "sprintf", "tolower", "toupper", "int", "sqrt", "rand",
  "srand", "system", "close", "fflush", "exp", "log", "sin", "cos", "atan2", 0 };
static N *expr(void); static N *stmt(void);
static void *am(u16 n) {                /* memory of the tree */
  char *r;
  n = AL(n);
  if (n > left) {
    struct Chunk *c = xm(sizeof(struct Chunk) + (n > 200 ? n : 200));
    c->next = chunks; chunks = c; mem = c->m; left = n > 200 ? n : 200;
  }
  r = mem; mem += n; left -= n;
  memset(r, 0, n);
  return r;
}
void BANKED(ak_free)(u8 lost) {              /* lost: after an error the heap was swept already */
  struct Chunk *c;
  if (lost) chunks = 0;
  while ((c = chunks) != 0) { chunks = c->next; xf(c); } left = 0; ak_rules = 0; ak_syms = 0; funs = 0; }
static char *as(cc *s) { return strcpy(am(strlen(s) + 1), s); }
static N *nd(u8 op, u8 x, N *a, N *b) { N *n = am(sizeof(N)); n->op = op; n->x = x; n->a = a; n->b = b; return n; }
static void err(void) {
  char t[12]; if (bad) return;
  bad = 1; ltoa10(line, t); errs("awk: syntax error at line", t, tok == '\n' ? "end of line" : tok ? ts : "end of program"); tok = 0; p = "";
}
static void text(char end) {            /* a string, or a regular expression as it is */
  Sb b; char c; u8 k, v;
  sb_init(&b);
  while (*p && *p != end) {
    if (*p == '\n') break;
    c = *p++;
    if (c == '\\' && *p) {
      c = *p++;
      if (end == '/') { if (c != '/') sb_c(&b, '\\'); }
      else switch (c) {
      case 'n': c = '\n'; break; case 't': c = '\t'; break; case 'r': c = '\r'; break; case 'a': c = 7; break;
      case 'b': c = 8; break; case 'f': c = 12; break; case 'v': c = 11; break; case '\n': line++; continue;
      default:
        if (c >= '0' && c <= '7') { v = c - '0'; for (k = 0; k < 2 && *p >= '0' && *p <= '7'; k++) v = v * 8 + (*p++ - '0'); c = v; }
      }
    }
    sb_c(&b, c);
  }
  { char *t = sb_done(&b); ts = as(t); xf(t); }
  if (*p != end) err(); else p++;
}
static void lex(void) {
  char c; cc *q; u8 n, i;
  for (;;) {
    if (*p == ' ' || *p == '\t' || *p == '\r') p++;
    else if (*p == '\\' && p[1] == '\n') { p += 2; line++; }
    else if (*p == '\\' && p[1] == '\r' && p[2] == '\n') { p += 3; line++; }
    else if (*p == '#') while (*p && *p != '\n') p++;
    else break;
  }
  q = p; c = *p; tv = 0;
  if (!c) { tok = T_EOF; return; }
  if (isdg((u8)c) || (c == '.' && isdg((u8)p[1]))) { Num *v = am(sizeof(Num)); tok = K_NUM; ak_num(&p, v); ts = (char *)v; return; }
  if (c == '"') { p++; text('"'); if (!bad) tok = K_STR; return; }
  if (isid((u8)c)) {
    while (isid((u8)*p)) p++;
    n = (u8)(p - q); ts = am(n + 1); memcpy(ts, q, n);
    for (i = 0; kw[i]; i++) if (eq(kw[i], ts)) { tok = K_BEGIN + i; return; }
    if (eq(ts, "func")) { tok = K_FUNC; return; }
    for (i = 0; bn[i]; i++) if (eq(bn[i], ts)) { tok = K_BI; tv = i; return; }
    tok = *p == '(' ? K_FN : K_NAME;
    return;
  }
  p++; tok = c; ts = am(2); ts[0] = c;
  if (c == '\n') { line++; return; }
  if (c == *p) switch (c) {
    case '&': p++; tok = K_AND; return; case '|': p++; tok = K_OR; return;
    case '+': p++; tok = K_INC; return; case '-': p++; tok = K_DEC; return;
    case '>': p++; tok = K_APP; return; case '=': p++; tok = K_REL; tv = C_EQ; return;
    case '*': p++; tok = c = '^'; break;
  }
  if (*p == '=') switch (c) {
    case '+': case '-': case '*': case '/': case '%': case '^': p++; tok = K_ASG; tv = c; return;
    case '<': p++; tok = K_REL; tv = C_LE; return; case '>': p++; tok = K_REL; tv = C_GE; return;
    case '!': p++; tok = K_REL; tv = C_NE; return;
  }
  if (c == '=') { tok = K_ASG; return; }
  if (c == '<') { tok = K_REL; tv = C_LT; return; }
  if (c == '>') { tok = K_REL; tv = C_GT; return; }
  if (c == '!' && *p == '~') { p++; tok = K_NM; }
}
static void need(u8 t) { if (tok != t) err(); else lex(); }
static void onl(void) { while (tok == '\n') lex(); }
static void oterm(void) { while (tok == '\n' || tok == ';') lex(); }
Sym *BANKED(ak_sym)(cc *name) {
  Sym *s;
  for (s = ak_syms; s; s = s->next) if (eq(s->name, name)) return s;
  s = am(sizeof(Sym) + strlen(name) + 1); strcpy(s->name, name);
  s->next = ak_syms; ak_syms = s;
  return s;
}
static N *name(void) {                  /* a variable: ts */
  N *l; u8 i = 0;
  for (l = locals; l; l = l->d, i++) if (eq((char *)l->a, ts)) return nd(O_LOC, i, 0, 0);
  l = nd(O_VAR, 0, (N *)ak_sym(ts), 0); if ((Sym *)l->a == ak_nf) l->x = 1;
  return l;
}
static Fun *fun(void) {
  Fun *f;
  for (f = funs; f; f = f->next) if (eq(f->name, ts)) return f;
  f = am(sizeof(Fun) + strlen(ts) + 1); strcpy(f->name, ts); f->next = funs; funs = f;
  return f;
}
static N *list(u8 end) {                /* expressions with commas up to end */
  N *h = 0, **t = &h; u8 g = nogt;
  nogt = 0; onl();
  if (tok != end) for (;;) { *t = expr(); t = &(*t)->d; onl(); if (tok != ',') break; lex(); onl(); }
  nogt = g; need(end);
  return h;
}
static u8 islv(N *n) { return n->op == O_VAR || n->op == O_LOC || n->op == O_FLD || n->op == O_IDX; }
static N *prim(void) {
  N *n; u8 t = tok, v = tv;
  switch (t) {
  case K_NUM: n = nd(O_NUM, 0, (N *)ts, 0); lex(); return n;
  case K_STR: n = nd(O_STR, 0, (N *)ts, 0); lex(); return n;
  case K_ASG: if (tv != '/') break; p--;        /* the regular expression /=.../ */
  case '/': text('/'); n = nd(O_RE, 0, (N *)ts, 0); if (!bad) lex(); return n;
  case '$':
    lex();
    if (tok == K_INC || tok == K_DEC) { v = tok; lex(); n = nd(O_PRE, v == K_INC, prim(), 0); }
    else if (tok == '-') { lex(); n = nd(O_NEG, 0, prim(), 0); }
    else n = prim();
    return nd(O_FLD, 0, n, 0);
  case '(':
    lex(); n = list(')');
    if (!n) { err(); break; }
    if (n->d) { if (tok == K_IN) { lex(); t = tok; v = 0; if (t != K_NAME) err(); n = nd(O_IN, 0, n, name()); lex(); return n; } return nd(O_LST, 0, n, 0); }
    return nd(O_LST, 1, n, 0);          /* (x = 1: one expression) */
  case K_NAME:
    n = name(); lex();
    if (tok == '[') { lex(); n = nd(O_IDX, 0, n, list(']')); }
    return n;
  case K_FN: { Fun *f = fun(); lex(); lex(); return nd(O_CALL, 0, (N *)f, list(')')); }
  case K_BI:
    lex();
    if (tok == '(') { lex(); n = list(')'); } else { n = 0; if (v != F_LENGTH) err(); }
    n = nd(O_BI, v, n, 0);
    { N *a = n->a; u8 k = 0; for (; a; a = a->d) k++; 
      if ((v == F_SPLIT || v == F_SUB || v == F_GSUB || v == F_MATCH || v == F_SUBSTR || v == F_INDEX || v == F_ATAN2) ? k < 2 :
        v != F_LENGTH && v != F_RAND && v != F_SRAND && v != F_FFLUSH && !k) err(); }
    return n;
  case K_GETL:
    lex(); n = nd(O_GETL, 0, 0, 0);
    if (tok == K_NAME || tok == '$') n->a = prim();
    if (tok == K_REL && tv == C_LT) { lex(); n->x = 1; n->b = prim(); }
    return n;
  }
  err(); return nd(O_STR, 0, (N *)"", 0);
}
static N *post(void) {
  N *n;
  if (tok == K_INC || tok == K_DEC) { u8 t = tok; lex(); n = prim(); if (!islv(n)) err(); return nd(O_PRE, t == K_INC, n, 0); }
  n = prim();
  if ((tok == K_INC || tok == K_DEC) && islv(n)) { n = nd(O_POST, tok == K_INC, n, 0); lex(); }
  return n;
}
static N *unary(void) {
  N *n; u8 t = tok;
  if (t == '!' || t == '-' || t == '+') { lex(); n = unary(); return nd(t == '!' ? O_NOT : t == '-' ? O_NEG : O_POS, 0, n, 0); }
  n = post();
  if (tok == '^') { lex(); n = nd(O_BIN, '^', n, unary()); }
  return n;
}
/* the levels: 1 || 2 && 3 in 4 ~ 5 < | 6 concatenation 7 + 8 * */
static N *bin(u8 l) {
  N *n, *m; u8 t;
  if (l > 8) return unary();
  n = bin(l + 1);
  while (!bad) {
    t = tok;
    switch (l) {
    case 1: if (t != K_OR) return n; lex(); onl(); n = nd(O_OR, 0, n, bin(2)); break;
    case 2: if (t != K_AND) return n; lex(); onl(); n = nd(O_AND, 0, n, bin(3)); break;
    case 3: if (t != K_IN) return n; lex(); if (tok != K_NAME) err(); n = nd(O_IN, 0, n, name()); lex(); break;
    case 4: if (t != '~' && t != K_NM) return n; lex(); n = nd(O_MAT, t == K_NM, n, bin(5)); break;
    case 5:
      if (t == '|' ) {
        cc *q = p; while (*q == ' ' || *q == '\t') q++;
        if (strncmp(q, "getline", 7)) return n;
        lex(); lex(); m = nd(O_GETL, 2, 0, n);
        if (tok == K_NAME || tok == '$') m->a = prim();
        n = m; break;
      }
      if (t != K_REL || (nogt && tv == C_GT)) return n;
      t = tv; lex(); n = nd(O_REL, t, n, bin(6)); break;
    case 6:
      if (t != K_NUM && t != K_STR && t != K_NAME && t != K_FN && t != K_BI && t != '$' && t != '(' && t != '-' && t != '+' && t != K_INC && t != K_DEC && t != '!') return n;
      if (t == '-' || t == '+') return n;
      n = nd(O_CAT, 0, n, bin(7)); break;
    case 7: if (t != '+' && t != '-') return n; lex(); n = nd(O_BIN, t, n, bin(8)); break;
    case 8: if (t != '*' && t != '/' && t != '%') return n; lex(); n = nd(O_BIN, t, n, bin(9)); break;
    }
  }
  return n;
}
static N *expr(void) {
  N *n = bin(1), *m; u8 t;
  if (tok == '?') { lex(); onl(); m = nd(O_COND, 0, n, expr()); onl(); need(':'); onl(); m->c = expr(); return m; }
  if (tok == K_ASG) {
    t = tv; m = n;
    if (!islv(n)) {                     /* a && b = 1 : the assignment belongs to the last operand */
      while (m->b && (m->op == O_AND || m->op == O_OR || m->op == O_MAT || m->op == O_REL || m->op == O_CAT) && !islv(m->b)) m = m->b;
      if (m->op == O_NOT) { if (!islv(m->a)) err(); lex(); onl(); m->a = nd(O_ASG, t, m->a, expr()); return n; }
      if (!m->b || !islv(m->b) || m->op == O_IN) err();
      lex(); onl(); m->b = nd(O_ASG, t, m->b, expr()); return n;
    }
    lex(); onl(); return nd(O_ASG, t, n, expr());
  }
  return n;
}
static N *simple(void) {                /* a statement which may stand in for ( ) */
  N *n, *a; u8 t = tok;
  if (t == K_PRINT || t == K_PRINTF) {
    N *h = 0, **q = &h;
    lex(); nogt = 1;
    if (tok != '\n' && tok != ';' && tok != '}' && tok != '|' && tok != K_REL && tok != K_APP && tok) {
      for (;;) { *q = expr(); q = &(*q)->d; if (tok != ',') break; lex(); onl(); }
      if (h->op == O_LST && !h->d) h = h->a;
    }
    n = nd(t == K_PRINT ? S_PRINT : S_PRINTF, 0, h, 0);
    if (tok == K_REL && tv == C_GT) n->x = 1; else if (tok == K_APP) n->x = 2; else if (tok == '|') n->x = 3;
    if (n->x) { lex(); n->b = bin(6); }
    nogt = 0;
    if (t == K_PRINTF && !h) err();
    return n;
  }
  if (t == K_DEL) {
    lex(); if (tok != K_NAME) err();
    a = name(); lex(); n = nd(S_DEL, 0, a, 0);
    if (tok == '[') { lex(); n->b = list(']'); }
    return n;
  }
  return nd(S_EXPR, 0, expr(), 0);
}
static void term(void) { if (tok == ';' || tok == '\n') oterm(); else if (tok != '}' && tok) err(); }
static N *block(void) {
  N *h = 0, **q = &h;
  need('{'); oterm();
  while (tok != '}' && tok && !bad) { *q = stmt(); q = &(*q)->d; oterm(); }
  need('}');
  return nd(S_BLK, 0, h, 0);
}
static N *body(void) { onl(); if (tok == ';') { lex(); return nd(S_BLK, 0, 0, 0); } return stmt(); }
static N *stmt(void) {
  N *n, *a; u8 t = tok;
  switch (t) {
  case '{': return block();
  case K_IF:
    lex(); need('('); a = list(')'); if (!a) err();
    n = nd(S_IF, 0, a, body());
    oterm(); if (tok == K_ELSE) { lex(); n->c = body(); }
    return n;
  case K_WHILE:
    lex(); need('('); a = list(')'); if (!a) err();
    return nd(S_WHILE, 0, a, body());
  case K_DO:
    lex(); n = nd(S_DO, 0, 0, body()); oterm();
    need(K_WHILE); need('('); n->a = list(')'); if (!n->a) err(); if (tok != '}') term();
    return n;
  case K_FOR:
    lex(); need('(');
    n = 0;
    if (tok != ';') {
      n = simple();
      if (tok == ')' && n->op == S_EXPR && n->a->op == O_IN && islv(n->a->a)) {     /* for (k in a) */
        a = n->a->a; lex(); n = nd(S_FORIN, 0, a, n->a->b); n->c = body(); return n;
      }
    }
    need(';'); onl(); a = nd(S_FOR, 0, n, 0);
    if (tok != ';') a->b = expr();
    need(';'); onl(); n = nd(0, 0, 0, 0);
    if (tok != ')') n->a = simple();
    need(')'); a->c = n; n->b = body();
    return a;
  case K_NEXT: n = nd(S_NEXT, 0, 0, 0); lex(); break;
  case K_BREAK: n = nd(S_BRK, 0, 0, 0); lex(); break;
  case K_CONT: n = nd(S_CONT, 0, 0, 0); lex(); break;
  case K_EXIT: case K_RET:
    lex(); n = nd(t == K_EXIT ? S_EXIT : S_RET, 0, 0, 0);
    if (tok != ';' && tok != '\n' && tok != '}' && tok) n->a = expr();
    break;
  default: n = simple();
  }
  term();
  return n;
}
u8 BANKED(ak_parse)(cc *t) {
  N **q, *n; Fun *f;
  for (q = &ak_rules; *q; q = &(*q)->d) ;
  p = t; bad = 0; line = 1; nogt = 0; locals = 0;
  lex(); oterm();
  while (tok && !bad) {
    if (tok == K_FUNC) {
      N **l; u8 k = 0;
      lex(); if (tok != K_NAME && tok != K_FN) err();
      f = fun(); if (f->def) err(); lex(); need('(');
      l = &f->par;
      for (onl(); tok == K_NAME; ) { *l = nd(O_STR, 0, (N *)ts, 0); l = &(*l)->d; k++; lex(); if (tok != ',') break; lex(); onl(); }
      need(')'); onl(); f->n = k; f->def = 1; locals = f->par; f->body = block(); locals = 0;
      oterm(); continue;
    }
    if (tok == K_BEGIN || tok == K_END) { n = nd(tok == K_BEGIN ? R_BEGIN : R_END, 0, 0, 0); lex(); if (tok != '{') err(); }
    else {
      n = nd(R_PAT, 0, 0, 0);
      if (tok != '{') { n->a = expr(); if (tok == ',') { lex(); onl(); n->op = R_RNG; n->b = expr(); } }
    }
    if (tok == '{') n->c = block(); else if (tok && tok != ';' && tok != '\n') err();
    *q = n; q = &n->d; oterm();
  }
  for (f = funs; f; f = f->next) if (!f->def && !bad) { bad = 1; errs("awk", f->name, "function not defined"); }
  return bad;
}
