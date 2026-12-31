/* lexer and parser */
#include "sh.h"
Src *src;
u8 ps2;                                 /* the next tty line is a continuation */
static u8 dfl;                          /* the last T_DSEMI: 0 = ;;  1 = ;&  2 = ;;& */
enum { T_EOF = 1, T_NL, T_WORD, T_SEMI, T_DSEMI, T_AMP, T_AND, T_OR, T_PIPE, T_LP, T_RP, T_REDIR };
static u8 tok;                          /* 0 = nothing read ahead */
static char *tokw;                      /* T_WORD: the raw text */
static u8 rop, rfd;                     /* T_REDIR */
static u8 cmdpos;                       /* aliases are looked up for the next word */
static Redir *hdocs[8]; static u8 nhd;  /* here-documents waiting for a new line */

void BANKED(src_push)(Src *s, u8 kind, cc *p, Str *st) {
  s->up = src; s->kind = kind; s->p = p; s->st = st; s->un = -1; s->own = 0; s->alias = 0; s->line = s->l0 = 1;
  src = s;
}
void BANKED(src_pop)(void) {
  Src *s = src;
  src = s->up;
  xf(s->own);
  if (s->kind == SRC_ALIAS) { xf(s->alias); xf(s); }
}
static i16 gc(void) {
  Src *s = src; i16 c;
  if (!s) return -1;
  if (s->un >= 0) { c = s->un; s->un = -1; return c; }
  switch (s->kind) {
  case SRC_STREAM: c = sgetc(s->st); if (c == '\n') s->line++; if (c == '\r') return gc(); return c;
  case SRC_TTY:
    if (!s->p) return -1;
    if (!*s->p) {
      char *l, *pr;
      xf(s->own); s->own = 0; s->p = "";
      pr = prompt_text(vgets(ps2 ? "PS2" : "PS1"));
      l = readline_(pr, 1);
      xf(pr);
      if (!l) { if (!ps2) s->p = 0; return -1; }
      if (*l) hist_add(l);
      { Sb b; sb_init(&b); sb_s(&b, l); sb_c(&b, '\n'); xf(l); l = sb_done(&b); }
      s->own = l; s->p = l; ps2 = 1;
    }
    return (u8)*s->p++;
  case SRC_ALIAS:
    if (!*s->p) { src_pop(); return gc(); }
    return (u8)*s->p++;
  }
  if (!*s->p) return -1;
  c = (u8)*s->p++;
  if (c == '\n') s->line++;
  return c;
}
static void ug(i16 c) { if (c >= 0) src->un = c; }

extern u8 ron; extern Src *rsrc;
void BANKED(synerr)(cc *t) {
  char *b = xm(12); u16 st = 2;
  if (interactive || !src) errs("syntax error near", 0, t);
  else { strcpy(b, "line "); ltoa10(src->line, b + 5); errs(pos.name, b, "syntax error near"); errs("  ", 0, t); }
  if (ron) {                            /* in eval or in a sourced file: only this line ends */
    Src *s = src;
    while (s && s->kind == SRC_ALIAS) s = s->up;
    if (s != rsrc) sh_abort(st);
  }
  sh_die(st);
}
Word *BANKED(mkword)(cc *s) { Word *w = xm(sizeof(Word) + strlen(s) + 1); w->next = 0; strcpy(w->s, s); return w; }
void BANKED(words_free)(Word *w) { Word *n; for (; w; w = n) { n = w->next; xf(w); } }

/* copy up to the closing character, quotes and nested $( ) respected;
   the opening one is already in b */
static void copy_dq(Sb *b);
static void copy_sq(Sb *b) {
  i16 c;
  do { c = gc(); if (c < 0) synerr("'"); sb_c(b, (char)c); } while (c != '\'');
}
static void copy_bal(Sb *b, char cl) {
  i16 c; u8 depth = 1, wl = 0, cs = 0, ws = 1; char wd[5];
  for (;;) {
    c = gc();
    if (c < 0) { char t[2]; t[0] = cl; t[1] = 0; synerr(t); }
    if (cl == ')') {                    /* case x in a) ... esac inside $( ) */
      if (isal((u8)c)) { if (wl < 5) wd[wl] = (char)c; wl++; }
      else {
        if (wl == 4 && ws) { wd[4] = 0; if (eq(wd, "case")) cs++; else if (eq(wd, "esac") && cs) cs--; }
        ws = isws((u8)c) || c == ';' || c == '(' || c == '&' || c == '|'; wl = 0;
      }
    }
    sb_c(b, (char)c);
    if (c == '\\') { c = gc(); if (c < 0) synerr("\\"); sb_c(b, (char)c); }
    else if (c == '\'') copy_sq(b);
    else if (c == '"') copy_dq(b);
    else if (c == '#' && cl == ')' && ws && b->n > 1 && isws(b->p[b->n - 2])) {
      while ((c = gc()) >= 0 && c != '\n') sb_c(b, (char)c);
      ug(c);
    }
    else if (c == cl) { if (cs && depth == 1) continue; if (!--depth) return; }
    else if ((c == '(' && cl == ')') || (c == '{' && cl == '}')) depth++;
  }
}
/* after a $ : ( { */
static void copy_dollar(Sb *b) {
  i16 c = gc();
  if (c == '(') { sb_c(b, '('); copy_bal(b, ')'); }
  else if (c == '{') { sb_c(b, '{'); copy_bal(b, '}'); }
  else ug(c);
}
static void copy_bq(Sb *b) {
  i16 c;
  do {
    c = gc(); if (c < 0) synerr("`");
    sb_c(b, (char)c);
    if (c == '\\') { c = gc(); sb_c(b, (char)c); c = 0; }
  } while (c != '`');
}
static void copy_dq(Sb *b) {
  i16 c;
  for (;;) {
    c = gc();
    if (c < 0) synerr("\"");
    sb_c(b, (char)c);
    if (c == '"') return;
    if (c == '\\') { c = gc(); if (c >= 0) sb_c(b, (char)c); }
    else if (c == '$') copy_dollar(b);
    else if (c == '`') copy_bq(b);
  }
}
static u8 meta(i16 c) {
  return c < 0 || c == ' ' || c == '\t' || c == '\n' || c == ';' || c == '&' || c == '|' || c == '<' || c == '>' || c == '(' || c == ')';
}
/* a word that begins with c; rx: after =~ ( ) | are ordinary */
static char *word_from(i16 c, u8 rx) {
  Sb b; u16 n; u8 d = 0;
  sb_init(&b);
  for (;;) {
    if (rx && c == '(') d++;
    else if (rx && c == ')' && d) d--;
    else if (rx && c == '|') ;
    else if (rx && d && c == ' ') ;
    else if (meta(c)) {
      if (c == '(' && b.n > 1 && b.p[b.n - 1] == '=') {   /* a=( ... ) */
        b.p[b.n] = 0; n = is_assign(b.p);
        if (n && (n == b.n - 1 || (b.p[n] == '+' && n == b.n - 2))) { sb_c(&b, '('); copy_bal(&b, ')'); c = gc(); continue; }
      }
      break;
    }
    if (c == '\\') {
      c = gc();
      if (c == '\n') { c = gc(); if (!b.n) while (c == ' ' || c == '\t') c = gc(); continue; }
      sb_c(&b, '\\'); if (c >= 0) sb_c(&b, (char)c);
    }
    else {
      sb_c(&b, (char)c);
      if (c == '\'') copy_sq(&b);
      else if (c == '"') copy_dq(&b);
      else if (c == '`') copy_bq(&b);
      else if (c == '$') {
        c = gc();
        if (c == '\'') { sb_c(&b, '\''); do { c = gc(); if (c < 0) synerr("'"); sb_c(&b, (char)c); if (c == '\\') { sb_c(&b, (char)gc()); c = 0; } } while (c != '\''); }
        else { ug(c); copy_dollar(&b); }
      }
    }
    c = gc();
  }
  ug(c);
  return sb_done(&b);
}
/* the raw words of a string: a=( list ) */
char *BANKED(lex_word1)(void) {
  i16 c;
  for (;;) {
    c = gc();
    if (c < 0) return 0;
    if (c == '#') { while ((c = gc()) >= 0 && c != '\n') ; continue; }
    if (!isws((u8)c)) break;
  }
  if (meta(c)) { char t[2]; t[0] = (char)c; t[1] = 0; synerr(t); }
  return word_from(c, 0);
}

static void read_hdocs(void) {
  u8 i, strip; Redir *r; char *d, *q; Sb b, l; i16 c; Word *w; u16 k;
  for (i = 0; i < nhd; i++) {
    r = hdocs[i];
    d = r->w->s; strip = r->q & 2;
    for (q = d; *q; q++) if (*q == '\'' || *q == '"' || *q == '\\') r->q |= 1;
    d = r->q & 1 ? expand1(d, 0) : sdup(d);
    sb_init(&b);
    for (;;) {
      sb_init(&l);
      while ((c = gc()) >= 0 && c != '\n') { if (strip && c == '\t' && !l.n) continue; sb_c(&l, (char)c); }
      q = sb_done(&l);
      if (eq(q, d) || (c < 0 && !*q)) { xf(q); break; }
      sb_s(&b, q);
      k = strlen(q);
      xf(q);
      if (!(r->q & 1) && k && b.p[b.n - 1] == '\\' && !(k > 1 && b.p[b.n - 2] == '\\')) b.n--;
      else sb_c(&b, '\n');
      if (c < 0) break;
    }
    xf(d);
    q = sb_done(&b); w = mkword(q); xf(q);
    xf(r->w); r->w = w;
  }
  nhd = 0;
}

static u8 aliased(cc *n) { Src *s; for (s = src; s; s = s->up) if (s->alias && eq(s->alias, n)) return 1; return 0; }

static u8 peek(void) {
  i16 c, d; Func *a; Src *s;
  if (tok) return tok;
again:
  do c = gc(); while (c == ' ' || c == '\t');
  if (c == '#') { while ((c = gc()) >= 0 && c != '\n') ; }
  if (c == '\\') { d = gc(); if (d == '\n') goto again; ug(d); }
  if (c < 0) return tok = T_EOF;
  rfd = 255;
  switch (c) {
  case '\n': if (nhd) read_hdocs(); return tok = T_NL;
  case ';':
    c = gc(); dfl = 0;
    if (c == ';') { c = gc(); if (c == '&') dfl = 2; else ug(c); return tok = T_DSEMI; }
    if (c == '&') { dfl = 1; return tok = T_DSEMI; }
    ug(c); return tok = T_SEMI;
  case '&':
    c = gc();
    if (c == '&') return tok = T_AND;
    if (c == '>') { rop = R_BOTH; c = gc(); if (c == '>') rop = R_BAPP; else ug(c); return tok = T_REDIR; }
    ug(c); return tok = T_AMP;
  case '|': c = gc(); if (c == '|') return tok = T_OR; if (c == '&') return tok = T_PIPE; ug(c); return tok = T_PIPE;
  case '(': return tok = T_LP;
  case ')': return tok = T_RP;
  }
  if (c == '<' || c == '>') {
redir:
    d = gc(); tok = T_REDIR;
    if (c == '<') {
      if (rfd == 255) rfd = 0;
      if (d == '<') {
        d = gc();
        if (d == '<') { rop = R_HSTR; return tok; }
        rop = R_HERE;
        if (d == '-') rop |= 128; else ug(d);
        return tok;
      }
      if (d == '&') rop = R_DUP; else if (d == '>') rop = R_RW; else { ug(d); rop = R_IN; }
    } else {
      if (rfd == 255) rfd = 1;
      if (d == '>') rop = R_APP; else if (d == '&') rop = R_DUP; else { if (d != '|') ug(d); rop = R_OUT; }
    }
    return tok;
  }
  tokw = word_from(c, 0);
  if (isdg(tokw[0]) && !tokw[1]) {      /* 2> */
    c = gc();
    if (c == '<' || c == '>') { rfd = tokw[0] - '0'; xf(tokw); goto redir; }
    ug(c);
  }
  if (cmdpos && aliases && (a = func_find(aliases, tokw)) != 0 && !aliased(tokw)) {
    s = xm(sizeof(Src));
    src_push(s, SRC_ALIAS, 0, 0);
    s->own = sdup((char *)a->body); s->p = s->own; s->alias = tokw;
    goto again;
  }
  return tok = T_WORD;
}
static void eat(void) { if (tok == T_WORD) xf(tokw); tok = 0; cmdpos = 0; }
static cc *const tnames[] = { "", "end of file", "newline", "", ";", ";;", "&", "&&", "||", "|", "(", ")", "redirection" };
static void unexpected(void) { peek(); synerr(tok == T_WORD ? tokw : tnames[tok]); }
static u8 isw(cc *s) { return peek() == T_WORD && eq(tokw, s); }
static void need(cc *s) { cmdpos = 1; if (!isw(s)) unexpected(); eat(); }
static void nls(void) { while (peek() == T_NL) eat(); }

static Node *mknode(u8 t, Node *a, Node *b) {
  Node *n = xm(sizeof(Node));
  memset(n, 0, sizeof(Node)); n->t = t; n->a = a; n->b = b;
  return n;
}
static Node *list(void);
static Node *command(void);

static cc *const closers[] = { "then", "do", "done", "fi", "elif", "else", "esac", "}", 0 };
static u8 at_end(void) {
  cc *const *p; u8 t;
  cmdpos = 1;
  t = peek();
  if (t == T_EOF || t == T_RP || t == T_DSEMI) return 1;
  if (t == T_WORD) for (p = closers; *p; p++) if (eq(*p, tokw)) return 1;
  return 0;
}
static u8 redirs(Node *n) {
  Redir *r, **q;
  if (peek() != T_REDIR) return 0;
  r = xm(sizeof(Redir));
  r->next = 0; r->op = rop & 127; r->fd = rfd; r->q = rop & 128 ? 2 : 0; r->w = 0;
  tok = 0;
  for (q = &n->r; *q; q = &(*q)->next) ;
  *q = r;
  if (peek() != T_WORD) unexpected();
  r->w = mkword(tokw); eat();
  if (r->op == R_HERE) { if (nhd >= 8) synerr("<<"); hdocs[nhd++] = r; }
  return 1;
}
static Node *block(void) { Node *n = list(); if (!n) unexpected(); return n; }
static Node *p_if(void) {
  Node *n = mknode(N_IF, 0, 0);
  n->a = block(); need("then"); n->b = block();
  cmdpos = 1;
  if (isw("elif")) { eat(); n->c = p_if(); return n; }
  if (isw("else")) { eat(); n->c = block(); }
  need("fi");
  return n;
}
/* the text of (( ... )) : both parentheses are read, returns up to )) */
static char *dparen(u8 sub) {            /* sub: ((a) b) is a subshell in a subshell: 0, and the text comes again */
  Sb b; u16 l; char *s; i16 c;
  sb_init(&b); if (sub) sb_c(&b, '('); copy_bal(&b, ')');
  s = sb_done(&b); l = strlen(s);
  c = gc();
  if (c != ')') {
    if (!sub) synerr("((");
    ug(c); { Src *a = xm(sizeof(Src)); src_push(a, SRC_ALIAS, s, 0); a->own = s; a->alias = sdup(""); a->line = src->up->line; }
    return 0;
  }
  s[l - 1] = 0;
  return s;
}
static u8 nest;                         /* in a loop or a function: a function here may be defined more than once */
static Node *do_group(void) { Node *b; u8 br = isw("{"); if (br) eat(); else need("do"); nest++; b = block(); nest--; need(br ? "}" : "done"); return b; }
static Node *p_for(u8 sel) {
  Node *n; Word **q; i16 c; char *s, *p, *e;
  if (!sel && peek() == T_LP) {
    tok = 0; if (gc() != '(') synerr("(");
    n = mknode(N_CFOR, 0, 0); q = &n->w;
    s = dparen(0);
    for (p = s; ; p = e + 1) {
      e = strchr(p, ';'); if (e) *e = 0;
      *q = mkword(p); q = &(*q)->next;
      if (!e) break;
    }
    xf(s);
    if (!n->w->next || !n->w->next->next || n->w->next->next->next) synerr("((");
    cmdpos = 1;
    if (peek() == T_SEMI) eat();
    cmdpos = 1; nls();
    n->a = do_group();
    return n;
  }
  if (peek() != T_WORD) unexpected();
  n = mknode(N_FOR, 0, 0); n->fl = sel; n->w = mkword(tokw); eat();
  q = &n->w->next; cmdpos = 0;
  nls();
  if (isw("in")) {
    eat(); n->fl |= 1;
    while (peek() == T_WORD) { *q = mkword(tokw); q = &(*q)->next; eat(); }
  }
  cmdpos = 1;
  c = peek();
  if (c == T_SEMI) eat();
  cmdpos = 1; nls();
  n->a = do_group();
  return n;
}
static Node *p_case(void) {
  Node *n, **q, *it; Word **w;
  if (peek() != T_WORD) unexpected();
  n = mknode(N_CASE, 0, 0); n->w = mkword(tokw); eat();
  nls(); if (!isw("in")) unexpected(); eat();
  q = &n->a;
  for (;;) {
    nls();
    if (isw("esac")) { eat(); break; }
    if (peek() == T_LP) eat();
    it = mknode(N_ITEM, 0, 0); *q = it; q = &it->b; w = &it->w;
    for (;;) {
      if (peek() != T_WORD) unexpected();
      *w = mkword(tokw); w = &(*w)->next; eat();
      if (peek() == T_PIPE) { eat(); continue; }
      if (peek() != T_RP) unexpected();
      eat(); break;
    }
    it->a = list();
    if (peek() == T_DSEMI) { it->fl = dfl; eat(); continue; }
    if (!isw("esac")) unexpected();
  }
  return n;
}
static Node *p_dbr(void) {                       /* [[ ... ]] */
  Node *n = mknode(N_DBR, 0, 0); Word **q = &n->w; i16 c, d; char t[3]; char *s; u8 rx = 0;
  for (;;) {
    do c = gc(); while (isws((u8)c));
    if (c < 0) synerr("[[");
    d = -1; t[0] = (char)c; t[1] = t[2] = 0;
    if (!rx) {
      if (c == '&' || c == '|') { d = gc(); if (d != c) synerr(t); t[1] = (char)d; }
      if (d >= 0 || c == '(' || c == ')' || c == '<' || c == '>') { *q = mkword(t); q = &(*q)->next; continue; }
    }
    s = word_from(c, rx);
    rx = eq(s, "=~");
    if (eq(s, "]]")) { xf(s); return n; }
    *q = mkword(s); q = &(*q)->next; xf(s);
  }
}
static Node *command(void) {
  Node *n = 0, *f; Word **q; i16 c; u8 t; char *s;
  cmdpos = 1;
  t = peek();
  if (t == T_LP) {
    tok = 0; c = gc();
    s = 0; if (c == '(') s = dparen(1); else ug(c);
    if (s) { n = mknode(N_ARI, 0, 0); n->w = mkword(s + 1); xf(s); }
    else { n = mknode(N_SUB, block(), 0); if (peek() != T_RP) unexpected(); eat(); }
  } else if (t == T_WORD) {
    c = tokw[0];
    if (c == '{' && isw("{")) { eat(); n = mknode(N_GRP, block(), 0); need("}"); }
    else if (c == 'i' && isw("if")) { eat(); n = p_if(); }
    else if (c == 'w' && isw("while")) { eat(); f = block(); n = mknode(N_WHILE, f, 0); n->b = do_group(); }
    else if (c == 'u' && isw("until")) { eat(); f = block(); n = mknode(N_UNTIL, f, 0); n->b = do_group(); }
    else if (c == 'f' && isw("for")) { eat(); n = p_for(0); }
    else if (c == 's' && isw("select")) { eat(); n = p_for(2); }
    else if (c == 'c' && isw("case")) { eat(); n = p_case(); }
    else if (c == '[' && isw("[[")) { eat(); n = p_dbr(); }
    else if (c == 'f' && isw("function")) {
      eat(); if (peek() != T_WORD) unexpected();
      n = mknode(N_FUNC, 0, 0); n->w = mkword(tokw); eat();
      if (peek() == T_LP) { eat(); if (peek() != T_RP) unexpected(); eat(); }
      nls(); n->fl = nest; nest++; n->a = command(); nest--;
      return n;
    }
  }
  if (n) { while (redirs(n)) ; return n; }
  if (t != T_WORD && t != T_REDIR) unexpected();
  if (at_end()) unexpected();
  n = mknode(N_CMD, 0, 0); q = &n->w; cmdpos = 0; c = 0;
  for (;;) {
    if (!c) cmdpos = 1;
    t = peek();
    if (t == T_WORD) {
      if (!is_assign(tokw)) c = 1;
      *q = mkword(tokw); q = &(*q)->next; eat();
    } else if (t == T_REDIR) redirs(n);
    else if (t == T_LP && n->w && !n->w->next && !n->r) {         /* f() */
      eat(); if (peek() != T_RP) unexpected(); eat();
      n->t = N_FUNC; cmdpos = 1; nls(); n->fl = nest; nest++; n->a = command(); nest--;
      return n;
    } else break;
  }
  return n;
}
static Node *pipeline(void) {
  Node *n, *m; u8 neg = 0, tm = 0;
  cmdpos = 1;
  if (isw("time")) { eat(); tm = 1; cmdpos = 1; }
  while (isw("!")) { eat(); neg ^= 1; cmdpos = 1; }
  n = command();
  if (peek() == T_PIPE) {
    n = mknode(N_PIPE, n, 0); m = n;
    while (peek() == T_PIPE) { eat(); cmdpos = 1; nls(); m->b = mknode(N_PIPE, command(), 0); m = m->b; }
  }
  if (neg) n = mknode(N_NOT, n, 0);
  if (tm) n = mknode(N_TIME, n, 0);
  return n;
}
static Node *andor(void) {
  Node *n = pipeline(); u8 t;
  while ((t = peek()) == T_AND || t == T_OR) {
    eat(); cmdpos = 1; nls();
    n = mknode(t == T_AND ? N_AND : N_OR, n, 0); n->b = pipeline();
  }
  return n;
}
/* commands up to a closing word; 0 = empty */
static Node *list(void) {
  Node *n = 0, *m, *k = 0; u8 t;
  for (;;) {
    cmdpos = 1; nls();
    if (at_end()) return n;
    m = andor();
    if (!n) n = m;
    else if (!k) { n = k = mknode(N_SEQ, n, m); }
    else { k->b = mknode(N_SEQ, k->b, m); k = k->b; }
    cmdpos = 1;
    t = peek();
    if (t == T_SEMI || t == T_AMP || t == T_NL) { eat(); continue; }
    return n;
  }
}
/* an error while a line was read: the rest of it goes; 1 = the end of the command cannot be found */
u8 BANKED(skip_line)(void) {
  i16 c;
  if (src->un == '\n' || tok == T_NL) return 0;
  if (src->line != src->l0) return 1;
  while ((c = gc()) >= 0 && c != '\n') ;
  return 0;
}
extern u8 depth;
/* between two commands of the prompt nothing else points to a variable, so the free memory can become one piece; the same goes for the
   outermost script when a big block has no room (a script in $(...) may stand in the middle of ${x#...}: depth) */
static void pack(void) {
  u8 t = src->kind == SRC_TTY;
  if ((t || (src->kind == SRC_STREAM && depth == 1 && heap_big() < 3000)) && heap_free() - heap_big() > 1500) heap_pack(t);
}
void BANKED(run_line_)(Node *n) {
  while (n->t == N_SEQ) { exec(n->a); if (flow) return; pack(); n = n->b; }
  exec(n);
}
Node *BANKED(parse_cmd)(u8 *eof) {
  Node *n = 0, *m, *k = 0; u8 t;
  if (src) {
    src->l0 = src->line;
    pack();
  }
  *eof = 0; tok = 0; nhd = 0; ps2 = 0; nest = 0;
  for (;;) {
    cmdpos = 1;
    t = peek();
    if (t == T_EOF) { *eof = 1; tok = 0; break; }
    if (t == T_NL) { eat(); break; }
    m = andor();
    if (!n) n = m;
    else if (!k) { n = k = mknode(N_SEQ, n, m); }
    else { k->b = mknode(N_SEQ, k->b, m); k = k->b; }
    cmdpos = 1;
    t = peek();
    if (t == T_SEMI || t == T_AMP) {
      eat();
      if (!nhd && (src->kind == SRC_STR || src->kind == SRC_STREAM) && heap_free() < 7700) break;            /* (a very long line: what is there runs first, its memory is needed for the rest and for the commands) */
      continue;
    }
    if (t == T_NL) { eat(); break; }
    if (t == T_EOF) { if (nhd) read_hdocs(); *eof = 1; tok = 0; break; }
    unexpected();
  }
  return n;
}
void BANKED(node_free)(Node *n) {
  Node *b; Redir *r, *q;
  while (n) {
    node_free(n->a); node_free(n->c);
    words_free(n->w);
    for (r = n->r; r; r = q) { q = r->next; xf(r->w); xf(r); }
    b = n->b; xf(n); n = b;
  }
}
static Word *wcopy(Word *w) {
  Word *r = 0, **q = &r;
  for (; w; w = w->next) { *q = xkeep(mkword(w->s)); q = &(*q)->next; }
  return r;
}
Node *BANKED(node_copy)(Node *n) {      /* for a function which is defined again and again; kept memory */
  Node *f = 0, **q = &f, *c; Redir *r, **p;
  for (; n; n = n->b) {
    c = xkeep(xm(sizeof(Node))); memcpy(c, n, sizeof(Node)); *q = c; q = &c->b; c->b = 0;
    c->a = node_copy(n->a); c->c = node_copy(n->c); c->w = wcopy(n->w);
    c->r = 0; p = &c->r;
    for (r = n->r; r; r = r->next) { *p = xkeep(xm(sizeof(Redir))); memcpy(*p, r, sizeof(Redir)); (*p)->w = wcopy(r->w); p = &(*p)->next; *p = 0; }
  }
  return f;
}
void BANKED(node_keep)(Node *n) {
  Redir *r; Word *w;
  for (; n; n = n->b) {
    xkeep(n); node_keep(n->a); node_keep(n->c);
    for (w = n->w; w; w = w->next) xkeep(w);
    for (r = n->r; r; r = r->next) { xkeep(r); xkeep(r->w); }
  }
}

u8 BANKED(bi_cmd)(char **v, u16 n) {    /* bi_find, but a `--` among the words is taken care of (dashes in trap.c). Here, because this bank is always in the memory */
  u16 i;
  for (i = 1; i < n; i++) if (v[i][0] == '-' && v[i][1] == '-' && !v[i][2]) return dashes(v, n);
  return bi_find(v[0]);
}
