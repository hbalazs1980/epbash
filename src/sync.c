/* sync: makes the second directory the same as the first, copies only what is new or changed */
#include "sh.h"
static u8 sn, sd, sc, sq; static u16 nnew, nchg, ndel, nsame, nerr; static u32 bytes;
static u8 stop(void) { con_brk(); if (!mc_on) chkint(); return intr || tr_pend || nerr > 20; }    /* (a full disk: every file would fail) */
static u8 isroot(cc *p) { return p[1] == ':' && p[2] == '/' && !p[3]; }
static u8 list(cc *p, Vec *f, Vec *d) { /* the names of the files and of the directories, sorted; 1: it could not be read to the end */
  Dir *x = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u8 r = 0;
  vec_init(f); vec_init(d);
  if (fs_opendir(x, p)) r = 1;
  else while (fs_readdir(x, e)) {
    if (e->attr & A_DIR) { if (!(isroot(p) && eq(e->name, "trash"))) vec_add(d, sdup(e->name)); }      /* (the trash stays where it is) */
    else vec_add(f, sdup(e->name));
  }
#ifndef HOST
  if (x->first == 3) r = 1;
#endif
  if (r) { errfs("sync", p); nerr++; }
  xf(x); xf(e); vec_sort(f, 0); vec_sort(d, 0);
  return r;
}
static void say(cc *w, cc *p) { if (!sq) { outs(w); outln(p); } if (tty(1)) con_flush(); }
static u8 differ(cc *a, cc *b) {        /* the contents (-c) */
  Str *s = str_open(a, 0), *t = str_open(b, 0); u16 n, m; u8 r = 1;
  if (s && t) for (;;) {
    if (stop()) break;
    n = sfill(s); m = sfill(t); if (n != m) break;
    if (!n) { r = 0; break; }
    if (memcmp(s->buf, t->buf, n)) break;
    s->pos += n; t->pos += n;
  }
  str_close(s); str_close(t);
  return r;
}
static u8 has(Vec *v, cc *s) { u16 i; for (i = 0; i < v->n; i++) if (eq(v->v[i], s)) return 1; return 0; }
static void walk(cc *a, cc *b, u8 made) {       /* made: b is not there (only with -n) */
  Vec f, d, g, h; u16 i; Ent *e = xm(sizeof(Ent)), *x = xm(sizeof(Ent)); char *p, *q; u8 r, k;
  r = list(a, &f, &d);
  if (sd && !r && !made) {              /* first what is not needed: this makes room. (Never after an error: everything would seem unneeded) */
    list(b, &g, &h);
    for (k = 0; k < 2; k++) {
      Vec *w = k ? &h : &g;
      for (i = 0; i < w->n && !stop(); i++) if (!has(k ? &d : &f, w->v[i])) {
        q = joinpath(b, w->v[i]); say("deleted  ", q); ndel++;
        if (!sn && (sd == 2 ? trash_put(q) != 0 : rm_tree(q) != 0)) nerr++;
        xf(q);
      }
    }
    vec_free(&g); vec_free(&h);
  }
  for (i = 0; i < f.n && !stop(); i++) {
    p = joinpath(a, f.v[i]); q = joinpath(b, f.v[i]);
    if (fs_stat(p, e)) { errfs("sync", p); nerr++; }
    else {
      r = made || fs_stat(q, x);
      if (!r && x->attr & A_DIR) { errs("sync", q, "is a directory"); nerr++; }
      else if (!r && e->size == x->size && (sc || (e->date == 0x21 && !e->time) ? !differ(p, q) : e->date == x->date && e->time == x->time)) nsame++;
      else if (!intr) {
        say(r ? "new      " : "changed  ", q);
        k = 0;
        if (!sn) { if (!r && x->attr & A_RO) fs_setattr(q, x->attr & ~A_RO, x->time, x->date); k = copy_file(p, q) != 0; }
        if (k) nerr++; else { bytes += e->size; if (r) nnew++; else nchg++; }
      }
    }
    xf(p); xf(q);
  }
  xf(e); xf(x); vec_free(&f);
  for (i = 0; i < d.n && !stop(); i++) {
    p = joinpath(a, d.v[i]); q = joinpath(b, d.v[i]); e = xm(sizeof(Ent)); r = made || fs_stat(q, e); k = !r && !(e->attr & A_DIR); xf(e);
    if (k) { errs("sync", q, "is a file"); nerr++; }
    else {
      if (r) { say("new      ", q); if (!sn && fs_mkdir(q)) { errfs("sync", q); nerr++; r = 2; } }
      if (r < 2) walk(p, q, r && sn);
    }
    xf(p); xf(q);
  }
  vec_free(&d);
}
/* 0x21, 0: 1980-01-01 00:00, the clock was not set, so the date says nothing: then the contents are compared too */
static void num(u16 n, cc *w) { outn(n); outs(w); }
i16 BANKED(c_sync)(i16 n, char **v) {
  i16 i = 1; char *p, *a, *b; Ent *e; u8 r, no = 0;
  sn = sd = sc = sq = 0; nnew = nchg = ndel = nsame = nerr = 0; bytes = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) switch (*p) {
    case 'n': sn = 1; break;
    case 'd': sd = 1; break;
    case 't': sd = 2; break;
    case 'c': sc = 1; break;
    case 'q': sq = 1; break;
    default: goto use;
  }
  if (n - i != 2) goto use;
  e = xm(sizeof(Ent)); r = fs_stat(v[i], e);
  if (r) { errfs("sync", v[i]); xf(e); return 2; }
  if (!(e->attr & A_DIR)) { errs("sync", v[i], "not a directory"); xf(e); return 2; }
  a = fs_abs(v[i]); b = fs_abs(v[i + 1]);
  r = clash(a, b); if (!r) r = clash(b, a);
  if (r) { errs("sync", v[i + 1], "one of the directories is inside the other"); goto bad; }
  if (fs_stat(b, e)) {                  /* the target is made, with the directories above it */
    no = sn;
    if (!sn) {
      for (p = b + 3; *p; p++) if (*p == '/') { *p = 0; if (fs_stat(b, e)) fs_mkdir(b); *p = '/'; }
      if (fs_mkdir(b)) { errfs("sync", v[i + 1]); goto bad; }
    }
  } else if (!(e->attr & A_DIR)) { errs("sync", v[i + 1], "not a directory"); goto bad; }
  xf(e);
  walk(a, b, no);
  xf(a); xf(b);
  if (sn) outs("(only a test) ");
  num(nnew, " new, "); num(nchg, " changed, "); if (sd) num(ndel, " deleted, "); num(nsame, " the same");
  if (nerr) { outs(", "); num(nerr, " errors"); }
  outs("; "); outn((bytes + 1023) >> 10); outln(sn ? " KB to copy" : " KB copied");
  return nerr || intr ? 1 : 0;
bad:
  xf(e); xf(a); xf(b); return 2;
use:
  errs("usage", v[0], "[-ndtcq] from-directory to-directory"); 
  outln("  -n only shows what would happen   -d deletes what is not in the first one\n  -t the same, into the trash   -c compares the contents too   -q quiet");
  return 2;
}
/* for asm.c: asm -E editor file keys: back to the editor after asm -e, on the bad line if there is one */
i16 BANKED(asm_back)(i16 n, char **v) {
  char *c[4], *t, *m, *l, *a; cc *w; Sb s; i16 k;
  if (n != 5) return 2;
  c[0] = v[2]; c[1] = v[3]; c[2] = v[4]; c[3] = 0;
  a = sdup("ASMERR"); w = var_get(a); t = w && *w ? sdup(w) : 0; m = 0;
  if (t && (l = strchr(t, '\t')) != 0) {
    *l++ = 0; m = strchr(l, '\t'); if (m) *m++ = 0; else m = l;
    c[1] = t; sb_init(&s);
    if (*l == '0') sb_s(&s, v[4]); else { sb_c(&s, 27); sb_s(&s, l); sb_c(&s, 'G'); }
    sb_s(&s, ":echo "); if (*l != '0') { sb_s(&s, l); sb_s(&s, ": "); }
    k = 94 - (i16)strlen(t) - s.n; if (k > 0) sb_sn(&s, m, (u16)k < strlen(m) ? (u16)k : strlen(m)); sb_c(&s, 13);
    m = c[2] = sb_done(&s);
  }
  var_unset(a); xf(a);
  k = run_argv(c, 3); if (m) xf(m); xf(t); return k;
}
/* For asm.c. A program which opens no channel itself gets a text screen (channel 1), the keyboard (2) and a stack, and RET is its end (then
   a key, and the BASIC or the shell comes). This is after the program (at e), its first three bytes (a, b) are a jump here meanwhile. It runs
   at 0080h; the source is tools/stub.asm, bytes 4, 5 and 10 are the first bytes of the program */
static const u8 stub[128] = {
  49,0,64,33,0,0,34,0,1,62,0,50,2,1,33,218,0,78,35,86,35,6,1,229,247,16,225,126,254,22,48,241,62,1,17,236,
  0,247,1,62,2,17,226,0,247,1,62,1,1,1,1,17,1,24,247,11,205,0,1,49,0,64,62,1,17,243,0,1,7,0,247,8,
  62,2,247,5,14,96,247,0,251,17,250,0,1,0,0,247,26,199,25,24,24,40,23,0,22,0,9,75,69,89,66,79,65,82,68,58,
  6,86,73,68,69,79,58,13,10,40,107,101,121,41,5,66,65,83,73,67 };
void BANKED(asm_stub)(Str *o, u16 e, u16 a, char b) {
  static const u8 cp[14] = { 0xF3, 0x21, 0, 0, 0x11, 0x80, 0, 0x42, 0x4B, 0xED, 0xB0, 0xC3, 0x80, 0 };      /* di: the stack at the start is 100h, an interrupt would write into the end of the copy (until 1.33.2; the first EXOS call lets them come again) */
  char c[142];
  memcpy(c, cp, 14); memcpy(c + 14, stub, 128);
  e += 14; c[2] = (char)e; c[3] = (char)(e >> 8); c[18] = (char)a; c[19] = (char)(a >> 8); c[24] = b;
  sputn(o, c, 142);
}
