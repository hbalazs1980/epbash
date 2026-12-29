/* what the shell does once: at its start and at its end */
#include "sh.h"
/* ---- aliases: here, because the start of the shell sets some */
void BANKED(alias_del)(cc *name) {
  Func **q, *f;
  for (q = &aliases; (f = *q) != 0; q = &f->next) if (eq(f->name, name)) { *q = f->next; xf(f->name); xf(f->body); xf(f); return; }
}
void BANKED(alias_set)(cc *name, cc *text) {
  Func *f;
  BANKED(alias_del)(name);
  f = xkeep(xm(sizeof(Func))); f->name = kdup(name); f->body = (Node *)kdup(text); f->next = aliases; aliases = f;
}
#ifndef HOST
void init_env(void); void ret_back(void);
/* The variables, the aliases and the directory for the time of a program, as bytes: as commands (declare -p) every line would need the parser
   and four banks, at 128 KB that took 40 seconds. First the directory, then records: 1, flags, name, then 1, value or (arrays) 2, number, value or 3, number, key, value, at the
   end 0; an alias: 2, name, text; the end: 0. What does not fit any more (max) is left out. */
static void z(Sb *b, cc *s) { sb_s(b, s); sb_c(b, 0); }
void BANKED(snap_put)(Sb *b, u16 max) {
  Var *v; Elem *e; Func *f; u16 n; char *q = xm(80);
  fs_getcwd(q); z(b, q); xf(q);
  for (v = vars; v; v = v->next) {
    n = b->n;
    sb_c(b, 1); sb_c(b, v->fl); z(b, v->name);
    if (v->val) { sb_c(b, 1); z(b, v->val); }
    for (e = v->el; e && b->n < max; e = e->next) { sb_c(b, e->k ? 3 : 2); sb_c(b, (char)e->i); sb_c(b, (char)(e->i >> 8)); if (e->k) z(b, e->k); z(b, e->v); }
    sb_c(b, 0); if (b->n > max) b->n = n;
  }
  for (f = aliases; f; f = f->next) { n = b->n; sb_c(b, 2); z(b, f->name); z(b, (char *)f->body); if (b->n > max) b->n = n; }
  sb_c(b, 0);
}
static cc *nx(cc *p) { return p + strlen(p) + 1; }
cc *BANKED(snap_get)(cc *p) {           /* what comes after it */
  Var *v; Elem *e, **q; Func *f; cc *n; u8 k, fl, bad;
  if ((bad = fs_chdir(p)) != 0) errfs("cd", p);
  p = nx(p);
  while ((k = *p++) != 0) {
    if (k == 2) {
      n = p; p = nx(p); f = func_find(aliases, n);
      if (!f || !eq((char *)f->body, p)) BANKED(alias_set)(n, p);
      p = nx(p); continue;
    }
    fl = *p++; v = var_make(p); p = nx(p);
    if (v->fl & VF_RO) v = 0; else { var_clear(v); v->fl = fl; q = &v->el; }      /* (readonly: bash.rc has made it) */
    while ((k = *p++) != 0) {
      if (k == 1) { if (v) v->val = kdup(p); p = nx(p); continue; }
      n = p; p += 2; if (k == 3) p = nx(p);
      if (v) { e = xkeep(xm(sizeof(Elem))); e->next = 0; e->i = (u8)n[0] | (u16)(u8)n[1] << 8; e->k = k == 3 ? kdup(n + 2) : 0; e->v = kdup(p); *q = e; q = &e->next; }
      p = nx(p);
    }
  }
  if (bad) { char *t = xm(80); fs_getcwd(t); var_set("PWD", t); xf(t); }
  return p;
}
/* A bash.rc which has only comments and lines like NAME=value, alias name='text' needs no parser (at 128 KB five seconds).
   0 = there is something else in it: the whole file has to be run */
static u8 rcline(char *p) {
  u8 a = 0, q; char *n, *v;
  while (*p == ' ' || *p == '\t') p++;
  if (!*p || *p == '#') return 1;
  if (!memcmp(p, "alias ", 6)) { a = 1; p += 6; while (*p == ' ') p++; }
  for (n = p; isid((u8)*p) || (a && (*p == '.' || *p == '-')); p++) ;
  if (p == n || *p != '=' || *n == '-' || (!a && isdg((u8)*n))) return 0;
  *p++ = 0; q = *p == '\'' || *p == '"' ? *p++ : 0;
  for (v = p; *p && *p != q; p++) if (q ? q == '"' && strchr("$`\\", *p) : !isid((u8)*p) && !strchr("/.:,-+%@", *p)) break;
  if (q) { if (*p != q) return 0; *p++ = 0; }
  while (*p == ' ' || *p == '\t') *p++ = 0;
  if (*p) return 0;
  if (a) BANKED(alias_set)(n, v); else var_set(n, v);
  return 1;
}
static u8 rcfast(cc *f) {
  Str *s = str_open(f, 0); char *l; u8 r = 1;
  if (s) { while (r && (l = sgets_(s)) != 0) { r = rcline(l); xf(l); } str_close(s); }
  return r;
}
/* Are the companions in /bin of the drive of the start older than those this shell came with? A program has "1.20.4  build 92  git ..." in it;
   the text is looked for where the known one has it, then (another version) around that place. No such file or text: not a word */
typedef struct { char nm[6], ver[8]; u16 bld, at; } Comp;
static const Comp comp[] = {
#include "../build/comps.inc"
  { "", "", 0, 0 } };
static u16 cbld(i16 h, char *b, u16 at, u16 n) {        /* n bytes from at: the number of the build, b = the version; 0 = not here */
  char *p, *q; i16 r; u8 i; u16 v = 0;
  fs_seek((u8)h, at); r = fs_read((u8)h, b, n); if (r < 24) return 0;
  for (p = b + 2, q = b + r - 14; p < q; p++) if (*p == ' ' && p[1] == ' ' && !memcmp(p + 2, "build ", 6)) {
    *p = 0; for (q = p + 8; isdg(*q); q++) v = v * 10 + (*q - '0');
    for (i = 0; p > b && (isdg(p[-1]) || p[-1] == '.') && i < 9; i++) p--;
    if (p == b || !i) return 0;               /* (the version begins before b) */
    memmove(b, p, i + 1); return v;
  }
  return 0;
}
static void comps(void) {
  const Comp *c; char *b = xm(560); i16 h; u16 v, a, e;
  for (c = comp; c->bld; c++) {
    b[0] = *vgets("HOME"); strcpy(b + 1, ":/bin/"); strcat(b, c->nm); strcat(b, ".com");
    if ((h = fs_open(b, 0)) < 0) continue;
    v = cbld(h, b, c->at - 16, 48);
    if (!v) for (a = c->at > 3000 ? (c->at - 3000) & 0xFE00 : 0, e = c->at ? c->at + 2000 : 60000u; a < e && !v; a += 512) v = cbld(h, b, a, 550);
    fs_close((u8)h);
    if (v && v < c->bld) { outs("\033[33m"); outs(c->nm); outc(' '); outs(b); outs(": a newer version is available ("); outs(c->ver); outs(")\033[0m\n"); }
  }
  xf(b);
}
extern u8 ret_st;
void BANKED(once)(u8 end) {
  Ent *e; char *t; i16 st;
  if (end) { flow = 0; if (tr_set & 1) trap_run(0); hist_save(); con_flush(); ret_exit(); hal_exit(); }
  init_env(); hist_init(); if (!ret_st) comps();
  t = sdup("bash.rc"); e = xm(sizeof(Ent)); st = fs_stat(t, e); xf(e);
  if (!st && !rcfast(t)) run_file(t, 0, 0, 0);
  xf(t); ret_back(); flow = 0;
}
#endif
