/* running the syntax tree */
#include "sh.h"
i16 status; u8 flow; i16 flown; u8 tr_set, tr_pend;
u8 opt_e, opt_x, opt_u, opt_f, opt_p, interactive, noerr;
jmp_buf top;
#ifndef HOST
#include "hal.h"
#endif
Func *funcs, *aliases;
u8 depth, cond;                  /* cond: set -e is off */
static cc *const decl[] = { "local", "export", "declare", "typeset", "readonly", 0 };

/* An error ends the line (or the command), not the whole script: in the outermost script the next line goes on. */
jmp_buf rj, lj; u8 ron, lon, rbk;      /* ron: rj is valid (a script runs); lon: lj is valid (sed, grep) */
Sub *subs, *rsub, rsb; u8 rin;     /* the open subshells; the outermost one which the error leaves */
void sh_die(i16 st) { status = st; ron = lon = 0; longjmp(top, 1); }
void sh_abort(i16 st) {
  Sub *q;
  if (lon) { status = st; bank_set(rbk); longjmp(lj, 1); }
  if (!ron || tr_set) sh_die(st);
  status = st; rin = 0;
  for (q = subs; q && q != rsub; q = q->up) { memcpy(&rsb, q, sizeof(Sub)); rin = 1; }
  bank_set(rbk); longjmp(rj, 1);
}
void chkint(void) {
#ifndef HOST
  con_brk();                            /* looks at the keyboard */
#endif
  if (intr && tr_set & 2) { intr = 0; tr_pend = 1; return; }
  if (intr) { intr = 0; fd[1] = fd[2] = con; outs("^C\n"); sh_die(130); }
}
#ifdef HOST                             /* (crt.s) */
Func *func_find(Func *l, cc *name) { for (; l; l = l->next) if (eq(l->name, name)) return l; return 0; }
#endif
void alias_del(cc *name) {
  Func **q, *f;
  for (q = &aliases; (f = *q) != 0; q = &f->next) if (eq(f->name, name)) { *q = f->next; xf(f->name); xf(f->body); xf(f); return; }
}
void alias_set(cc *name, cc *text) {
  Func *f;
  alias_del(name);
  f = xkeep(xm(sizeof(Func))); f->name = kdup(name); f->body = (Node *)kdup(text); f->next = aliases; aliases = f;
}
void drop_func(Func *f) {               /* takes it off the list; freed when idle */
  Func **q;
  for (q = &funcs; *q; q = &(*q)->next) if (*q == f) { *q = f->next; break; }
  f->dead = 1;
  if (!f->refs) { node_free(f->body); xf(f->name); xf(f); }
}

/* ---- redirections ------------------------------------------------- */
typedef struct Sv { struct Sv *next; u8 n; Str *s; } Sv;
static void setfd(u8 n, Str *s, Sv **sv) {
  Sv *v;
  if (sv) { v = xm(sizeof(Sv)); v->n = n; v->s = fd[n]; v->next = *sv; *sv = v; }
  else str_close(fd[n]);
  fd[n] = s;
}
static u8 redirect(Redir *r, Sv **sv) { /* 0 = ok */
  Str *s; char *t; u8 f;
  for (; r; r = r->next) {
    f = r->fd == 255 ? 1 : r->fd;
    if (r->op == R_HERE || r->op == R_HSTR) {
      t = r->q & 1 ? sdup(r->w->s) : expand1(r->w->s, r->op == R_HERE ? X_HERE : 0);
      s = str_mem(); { cc *p = t; while (*p) sputc(s, *p++); }
      if (r->op == R_HSTR) sputc(s, '\n');
      str_rewind(s); xf(t);
      setfd(f, s, sv);
      continue;
    }
    { Vec v; vec_init(&v); expand(r->w->s, X_FULL, &v);
      if (v.n != 1) { errs(r->w->s, 0, "ambiguous redirect"); vec_free(&v); return 1; }
      t = v.v[0]; xf(v.v); }
    if (r->op == R_DUP) {
      if (*t == '-') s = 0;
      else {
        if (!isdg((u8)*t) || t[1] || !fd[*t - '0']) { errs(t, 0, "bad file descriptor"); xf(t); return 1; }
        s = fd[*t - '0']; if (s != con) s->refs++;
      }
      xf(t); setfd(f, s, sv);
      continue;
    }
    con_flush();
    if (r->op == R_OUT || r->op == R_BOTH) { Str *o; for (f = 0; f < 10; f++) if ((o = fd[f]) != 0 && o->type == S_FILE) str_flush(o); f = r->fd == 255 ? 1 : r->fd; }
    s = str_open(t, r->op == R_IN ? 0 : r->op == R_APP || r->op == R_BAPP || r->op == R_RW ? 2 : 1);
    if (!s) { errfs(t, 0); xf(t); return 1; }
    xf(t);
    setfd(f, s, sv);
    if (r->op == R_BOTH || r->op == R_BAPP) { if (s != con) s->refs++; setfd(2, s, sv); }
  }
  return 0;
}
static void unredirect(Sv *v) {
  Sv *n;
  for (; v; v = n) { n = v->next; str_close(fd[v->n]); fd[v->n] = v->s; xf(v); }
}

/* ---- commands ----------------------------------------------------- */
const Bi *bi_find(cc *name) {
  u8 a = 0, z = nbis, m; i16 r;         /* the table is sorted (build_host.sh checks it) */
  while (a < z) {
    m = (u8)(a + z) >> 1; r = strcmp(bis[m].name, name);
    if (!r) return &bis[m];
    if (r < 0) a = m + 1; else z = m;
  }
  return 0;
}
/* a file to run: name, name.sh, name.com in the directories of PATH */
static char *try3(cc *base) {
  static cc *const ext[] = { "", ".sh", ".com", 0 };
  cc *const *e; char *t; Ent *en; Sb b;
  for (e = ext; *e; e++) {
    sb_init(&b); sb_s(&b, base); sb_s(&b, *e); t = sb_done(&b);
    en = xm(sizeof(Ent));
    if (!fs_stat(t, en) && !(en->attr & A_DIR)) { xf(en); return t; }
    xf(en); xf(t);
  }
  return 0;
}
char *find_cmd(cc *name) {
  cc *p; char *d, *t, *r; cc *e; u16 n;
  if (strchr(name, '/') || strchr(name, ':')) return try3(name);
  for (p = vgets("PATH"); *p; ) {
    e = strchr(p, ';'); n = e ? (u16)(e - p) : strlen(p);
    d = xm(n + 1); memcpy(d, p, n); d[n] = 0;
    if (n) {
      t = eq(d, ".") ? sdup(name) : joinpath(d, name);
      r = try3(t); xf(t);
      if (r) { xf(d); return r; }
    }
    xf(d);
    p += n; if (*p) p++;
  }
  return 0;
}
static void sub_in(Sub *s) {
  s->cwd = xm(80); fs_getcwd(s->cwd);  /* first of all: an error goes back to these */
  s->e = opt_e; s->x = opt_x; s->u = opt_u; s->f = opt_f; s->p_ = opt_p;
  s->up = subs; subs = s;
  s->tr = tr_set ? trap_in() : 0;
  scope_push(1);
  s->p = pos; pos.own = 0; if (pos.v) { /* a private vector of the same strings */
    char **v = xm((pos.n + 1) * sizeof(char *)); memcpy(v, pos.v, (pos.n + 1) * sizeof(char *)); pos.v = v; }
}
static void sub_out(Sub *s) {
  char *t;
  subs = s->up;
  if (tr_set & 1) trap_run(0);
  t = xm(80);
  if (pos.own) pos_free(); else xf(pos.v);
  pos = s->p;
  fs_getcwd(t); if (!eq(t, s->cwd)) fs_chdir(s->cwd);
  xf(t); xf(s->cwd);
  opt_e = s->e; opt_x = s->x; opt_u = s->u; opt_f = s->f; opt_p = s->p_;
  scope_pop();
  if (tr_set || s->tr) trap_out(s->tr);
}
/* run the current source to its end */
i16 run_src(void) {
  Node *n; u8 eof;
  do {
    if (tr_pend) { tr_pend = 0; trap_run(1); if (flow) break; }
    n = parse_cmd(&eof);
    if (n) { exec(n); node_free(n); }
    if (flow) break;
  } while (!eof);
  return status;
}
i16 run_string(cc *s) {
  Src sr;
  src_push(&sr, SRC_STR, s, 0);
  run_src();
  src_pop();
  return status;
}
char *cmdsub(cc *text) {
  Str *o = fd[1], *m; Sub sb; Sb b; i16 c; char *r;
  con_flush();
  if (++depth > 20) { errs("$(", 0, "too deep"); sh_die(1); }
  m = str_mem(); fd[1] = m;
  sub_in(&sb);
  if (*text == '<' && text[1] != '<') { /* $(<file) */
    Str *f; char *t;
    for (text++; isws((u8)*text); text++) ;
    t = expand1(text, 0); f = str_open(t, 0);
    if (!f) errfs(t, 0); else { str_copy(f, m); str_close(f); }
    xf(t);
  } else {
    char *t = sdup(text);
    run_string(t); xf(t);
  }
  if (flow) flow = 0;
  sub_out(&sb);
  depth--;
  str_close(fd[1] == m ? 0 : fd[1]); fd[1] = o;
  str_rewind(m);
  sb_init(&b);
  while ((c = sgetc(m)) >= 0) if (c) sb_c(&b, (char)c);
  str_close(m);
  while (b.n && b.p[b.n - 1] == '\n') b.n--;
  r = sb_done(&b);
  return r;
}
u8 extis(cc *p, cc *e) {                /* does p end with e (small letters)? */
  u8 n = strlen(p), k = strlen(e);
  if (n < k) return 0;
  for (p += n - k; *p; p++, e++) if (lo((u8)*p) != (u8)*e) return 0;
  return 1;
}
/* a script or a program from the disk */
i16 run_file(cc *path, char **v, u16 n, u8 child) {
  Str *s; Sub sb; Src sr; Args old; i16 c; u16 i; char **nv; u8 inter = interactive;
  s = str_open(path, 0);
  if (!s) { errfs(path, 0); return status = 127; }
  c = sgetc(s);
  if (c == 0 || extis(path, ".bas")) {      /* an Enterprise program */
#ifndef HOST
    u8 bas = c || sgetc(s) == 4;
    str_close(s);
    return run_prog(path, v, n, bas);
#endif
  }
  if (c >= 0) s->pos--;
  if (++depth > 12) { errs(path, 0, "too deep"); sh_die(1); }
  if (child) {
    sub_in(&sb); xf(pos.v);
    nv = xm((n + 1) * sizeof(char *)); for (i = 0; i < n; i++) nv[i] = v[i]; nv[n] = 0;
    pos.v = nv; pos.n = n; pos.name = sdup(path); pos.own = 0; interactive = 0; opt_e = opt_x = opt_u = opt_f = opt_p = 0;
  } else if (n) {
    old = pos; nv = xm((n + 1) * sizeof(char *)); for (i = 0; i < n; i++) nv[i] = v[i]; nv[n] = 0;
    pos.v = nv; pos.n = n; pos.own = 0;
  }
  src_push(&sr, SRC_STREAM, 0, s);
  status = 0;
  run_top();
  src_pop();
  str_close(s);
  if (child) {
    if (flow) flow = 0;
    xf(pos.name); interactive = inter;
    sub_out(&sb);
  } else {
    if (n) { if (pos.own) pos_free(); else xf(pos.v); pos = old; }
    if (flow == FL_RET) flow = 0;
  }
  depth--;
  return status;
}
static i16 run_func(Func *f, char **v, u16 n) {
  Args old; u16 i; u8 e = tr_set & 4;    /* the ERR trap is not for the inside */
  tr_set ^= e;
  old = pos;
  if (++depth > 20) { errs(f->name, 0, "too deep"); sh_die(1); }
  pos.n = n - 1; pos.own = 0; pos.name = old.name;
  pos.v = xm((n + 1) * sizeof(char *));
  for (i = 1; i <= n; i++) pos.v[i - 1] = i < n ? v[i] : 0;
  scope_push(0);
  f->refs++;
  exec(f->body);
  f->refs--;
  if (f->dead && !f->refs) { node_free(f->body); xf(f->name); xf(f); }
  scope_pop();
  if (pos.own) pos_free(); else xf(pos.v);
  pos = old;
  if (flow == FL_RET || flow == FL_BRK || flow == FL_CONT) flow = 0;
  depth--; tr_set |= e;
  return status;
}
#ifndef HOST
extern u8 bc_bank; extern Bfn bc_fn;
i16 bcall_(i16 argc, char **argv);
#endif
i16 run_argv(char **v, u16 n) {
  Func *f; const Bi *b; char *p;
  chkint();
  if ((f = func_find(funcs, v[0])) != 0) return run_func(f, v, n);
  if ((b = bi_find(v[0])) != 0) {
#ifdef HOST
    status = b->bank & 128 ? leaf(b, n, v) : b->fn(n, v);
#else
    if (b->bank & 128) status = leaf(b, n, v); else { bc_bank = b->bank; bc_fn = b->fn; status = bcall_(n, v); }
#endif
    if (tty(1)) con_flush();
    return status;
  }
  if (v[0][0] && v[0][1] == ':' && !v[0][2]) { char *c[3]; c[0] = "cd"; c[1] = v[0]; c[2] = 0; return run_argv(c, 2); }     /* b: = the other drive */
  if (v[0][0] == ':' && v[0][1]) {      /* :command = an EXOS / EXDOS command */
    Sb s; u16 i;
    sb_init(&s); sb_s(&s, v[0] + 1);
    for (i = 1; i < n; i++) { sb_c(&s, ' '); sb_s(&s, v[i]); }
    p = sb_done(&s); con_flush();
    scr_sync(1); status = hal_ext(p); scr_sync(2);
    if (status) errs(p, 0, "not understood");
    xf(p);
    return status;
  }
  p = find_cmd(v[0]);
  if (!p) { errs(v[0], 0, "command not found"); return status = 127; }
  run_file(p, v + 1, n - 1, 1);
  xf(p);
  return status;
}
static u8 isdecl(cc *w) { cc *const *d; for (d = decl; *d; d++) if (eq(*d, w)) return 1; return 0; }

static void simple(Node *n) {
  Vec v; Word *w, *w0; Sv *sv = 0; u8 pre = 0, dc = 0, ex = 0; u16 i; i16 a; Vec late; char *t, *u;
  vec_init(&v); vec_init(&late);
  for (w = n->w; w && is_assign(w->s); w = w->next) pre = 1;
  w0 = w;
  status = w0 ? status : 0;
  if (w && isdecl(w->s)) dc = 1;
  for (; w; w = w->next) {
    if (dc && w != w0 && (a = is_assign(w->s)) != 0) {
      t = w->s + a; if (*t == '+') t++;
      u = strchr(t, '{');
      if (u && t[1] != '(' && u[-1] != '$') expand(w->s, X_BRACE, &v);  /* local a={1,2} */
      else if (*t == '=' && t[1] == '(') {   /* local a=( ... ): the name now, the list later */
        t = sdup(w->s); t[a] = 0; vec_add(&v, t); vec_add(&late, sdup(w->s));
      } else {
        Sb b; char c;
        c = t[1]; t[1] = 0; sb_init(&b); sb_s(&b, w->s); t[1] = c;
        u = expand1(t + 1, 0); sb_s(&b, u); xf(u);
        vec_add(&v, sb_done(&b));
      }
    } else expand(w->s, X_FULL, &v);
  }
  if (opt_x) {
    Str *o = fd[1]; fd[1] = fd[2]; outs(vgets("PS4"));
    for (w = n->w; w != w0; w = w->next) { outs(w->s); outc(w->next ? ' ' : '\n'); }
    for (i = 0; i < v.n; i++) { if (i) outc(' '); outs(v.v[i]); }
    if (v.n) nl();
    fd[1] = o;
  }
  if (v.n && eq(v.v[0], "exec")) ex = 1;
  if (redirect(n->r, ex ? 0 : &sv)) { status = 1; goto out; }
  if (!v.n) {
    for (w = n->w; w != w0; w = w->next) do_assign(w->s);
  } else {
    if (pre) {
      scope_push(0);
      for (w = n->w; w != w0; w = w->next) {
        a = is_assign(w->s); t = sdup(w->s); t[a] = 0;
        u = (char *)var_get(t); u = u ? sdup(u) : 0;      /* v=$v:x sees the old value */
        { char *val = expand1(strchr(w->s, '=') + 1, 0); var_local(t); var_make(t)->fl |= VF_X; if (w->s[a] == '+' && u) { var_set(t, u); } 
          { Sb b; sb_init(&b); sb_s(&b, t); if (w->s[a] == '+') sb_c(&b, '+'); sb_c(&b, '='); sb_s(&b, val); xf(val); val = sb_done(&b); assign_text(val); xf(val); } }
        xf(u); xf(t);
      }
    }
    run_argv(v.v, v.n);
    for (i = 0; i < late.n; i++) do_assign(late.v[i]);
    if (pre) scope_pop();
  }
out:
  if (sv) unredirect(sv);
  if (werr) { werr = 0; status = 1; }
  vec_free(&v); vec_free(&late);
}
u8 loopend(void) {
  chkint();
  if (!flow) return 0;
  if (flow == FL_BRK) { if (--flown <= 0) flow = 0; return 1; }
  if (flow == FL_CONT) { if (--flown <= 0) { flow = 0; return 0; } return 1; }
  return 1;
}
static u8 test(Node *n) { u8 r; cond++; r = exec(n) == 0; cond--; return r; }
static i32 ari(cc *w) { char *t = expand1(w, X_HERE); i32 v; v = arith(t); xf(t); return v; }

u8 pst[8], npst;                        /* PIPESTATUS (npst = 0: a simple command, only $?) */
static void pipe_(Node *n) {
  u8 k = 0; Str *in = fd[0], *o = fd[1], *m; Sub sb; u8 first = 1, wrap, e = tr_set & 4;
  tr_set ^= e;
  for (; n; n = n->b) {
    m = 0;
    if (n->b) { con_flush(); m = str_mem(); fd[1] = m; } else fd[1] = o;
    wrap = n->b && n->a->t != N_CMD;
    if (wrap) sub_in(&sb);
    exec(n->a);
    if (wrap) sub_out(&sb);
    if (k < sizeof(pst)) pst[k++] = (u8)status;
    if (flow == FL_EXIT && n->b) flow = 0;
    if (!first) str_close(fd[0]);
    first = 0;
    if (m) { str_rewind(m); fd[0] = m; } else fd[0] = in;
  }
  fd[1] = o; tr_set |= e; npst = k;
  if (opt_p) while (!status && k) status = pst[--k];
}
i16 exec(Node *n) {
  Sv *sv = 0; Word *w; Node *i; char *t, *u; u16 k; u8 any;
  while (n) {
    if (tr_pend) { tr_pend = 0; trap_run(1); }
    if (flow) return status;
#ifndef HOST
    { u8 here; if ((u16)&here < 0xF200u) { errs("stack overflow", 0, 0); sh_die(1); } }
#endif
    if (n->t == N_SEQ) { exec(n->a); n = n->b; continue; }
    if (n->t == N_CMD) { simple(n); npst = 0; goto chk; }
    if (n->r && redirect(n->r, &sv)) { unredirect(sv); return status = 1; }
    switch (n->t) {
    case N_PIPE: pipe_(n); break;
    case N_AND: if (test(n->a) && !flow) exec(n->b); return status;
    case N_OR: if (!test(n->a) && !flow) exec(n->b); return status;
    case N_NOT: cond++; exec(n->a); cond--; status = !status; return status;
    case N_SUB: { Sub s; sub_in(&s); exec(n->a); if (flow) flow = 0; sub_out(&s); break; }
    case N_GRP: exec(n->a); break;
    case N_IF: if (test(n->a)) exec(n->b); else if (flow) ; else if (n->c) exec(n->c); else status = 0; break;
    case N_WHILE: case N_UNTIL:
      k = 0;
      while (test(n->a) == (n->t == N_WHILE) && !flow) { exec(n->b); k = status; if (loopend()) break; }
      if (!flow) status = k;
      else loopend();
      break;
    case N_FOR: {
      Vec v; char *nm = n->w->s; u16 j;
      if (n->fl & 2) { select_(n); break; }
      vec_init(&v);
      if (n->fl) for (w = n->w->next; w; w = w->next) expand(w->s, X_FULL, &v);
      else for (j = 0; j < pos.n; j++) vec_add(&v, sdup(pos.v[j]));
      if (!v.n) status = 0;
      for (j = 0; j < v.n; j++) { var_set(nm, v.v[j]); exec(n->a); if (loopend()) break; }
      vec_free(&v);
      break; }
    case N_CFOR:
      w = n->w; if (*w->s) ari(w->s);
      status = 0; k = 0;
      while (!*w->next->s || (isws(*w->next->s) && !w->next->s[1]) || ari(w->next->s)) {
        exec(n->a); k = status; if (loopend()) break;
        if (*w->next->next->s) ari(w->next->next->s);
      }
      break;
    case N_CASE: {
      t = expand1(n->w->s, 0); any = 0;
      for (i = n->a; i; i = i->b) {
        for (w = i->w; w; w = w->next) { u = expand1(w->s, X_PAT); k = match(u, t); xf(u); if (k) break; }
        if (!w) continue;
        for (any = 1; ; i = i->b) { if (i->a) exec(i->a); else status = 0; if (flow || i->fl != 1 || !i->b) break; }   /* ;& = on into the next one */
        if (flow || i->fl != 2) break;  /* ;;& = look for more matches */
      }
      if (!any) status = 0;
      xf(t);
      break; }
    case N_FUNC: {
      Func *f = func_find(funcs, n->w->s);
      if (f) drop_func(f);
      f = xkeep(xm(sizeof(Func)));
      f->name = kdup(n->w->s); f->refs = f->dead = 0;
      if (n->fl) f->body = node_copy(n->a); else { node_keep(f->body = n->a); n->a = 0; }
      f->next = funcs; funcs = f;
      status = 0;
      break; }
    case N_DBR: status = dbracket(n->w); break;
    case N_ARI: status = ari(n->w->s) == 0; break;
    case N_TIME: k = hal_ticks(); exec(n->a); k = hal_ticks() - k;
      { Str *o = fd[1]; fd[1] = fd[2]; outs("\nreal\t"); outn(k / 60); outc('m'); outn(k % 60); outs("s\n"); fd[1] = o; }
      break;
    }
    if (sv) unredirect(sv);
chk:
    if (status && !cond && !flow) {
      if (tr_set & 4 && (n->t <= N_PIPE || n->t == N_SUB || n->t >= N_DBR)) trap_run(2);
      if (opt_e && n->t != N_IF && n->t != N_WHILE && n->t != N_UNTIL) flow = FL_EXIT;
    }
    return status;
  }
  return status;
}
u8 mc_on;                               /* the file manager is on the screen */
void exec_reset(void) {                 /* after an abort */
  Func *f;
#ifndef HOST
  if (mc_on) { mc_on = 0; mc_end(); }
#endif
  depth = cond = 0; flow = 0; nocase = 0; subs = 0;
  trap_abort();
  for (f = funcs; f; f = f->next) f->refs = 0;
  while (scope_lvl) scope_pop();
}
