/* mcedit: the files, the clip file, commands of the shell, the start. No variables that must last are in this bank (a command that is run
   from here may push it out): they are in me (heap). A file is never cut before the new text is safe on the disk (save mode "Safe save"). */
#include "sh.h"
#ifndef HOST
#include "mced.h"
#include "hal.h"
extern u8 fs_seg, banklk, depth, cond; extern Sub *subs; extern char *sdir; extern u16 bsp;
#include "mcedu.h"
/* ---- files ---------------------------------------------------------- */
static u8 rdfile(cc *nm, u8 raw) {      /* into the empty text; 0 = done, 1 = disk, 2 = too big */
  i16 h = fs_open(nm, 0), k; u16 r; u8 e = 0;
  if (h < 0) return 1;
  for (;;) {
    r = OP(O_LOADSEG, 0, 0, 0); if (!r) { e = 2; k = fs_read((u8)h, me->tb, 1); if (!k) e = 0; break; }
    fs_seg = (u8)r; k = fs_read((u8)h, (void *)(0x4000 | me->rv), me->rc); fs_seg = 0;
    if (k <= 0) { if (k < 0) e = 1; break; }
    OP(O_LOADSEG, (u16)k, 0, 0);
  }
  fs_close((u8)h); if (e) return e;
  if (!raw && OP(O_STRIP, 0, 0, 0)) {   /* CR LF: only when every line ends so; else the file stays as it is, with ^M */
    if (OP(O_STRIP, 1, 0, 0) != me->w.nl) { OP(O_FREE, 0, 0, 0); if (!OP(O_NEW, 0, 0, 0)) return 2; return rdfile(nm, 1); }
    me->w.lb = 1; OP(O_SET, 0, 0, 0);
  }
  return 0;
}
static u8 put_(u8 h, u16 a, u16 b, u8 *x) {     /* the bytes a..b of the text; x: LF -> CR LF or CR through this buffer. 1 = error */
  u16 k, n, i; i16 r; u8 *q;
  if (!x) {                             /* straight from the segments; a, b: places in them */
    while (a < b) { n = 0x4000 - ((u16)a & 0x3FFF); if (n > b - a) n = (u16)(b - a); fs_seg = me->w.sg[(u8)(a >> 14)]; r = fs_write(h, (void *)(0x4000 | ((u16)a & 0x3FFF)), n); fs_seg = 0; if (r != (i16)n) return 1; a += n; }
    return 0;
  }
  while (a < b) {
    n = b - a > TBUF ? TBUF : (u16)(b - a); OP(O_RD, a, me->tb, n); a += n; q = x;
    for (i = 0; i < n; i++) { u8 c = me->tb[i]; if (c == '\n') { *q++ = '\r'; if (me->w.lb == 2) continue; } *q++ = c; }
    k = q - x; if (fs_write(h, x, k) != (i16)k) return 1;
  }
  return 0;
}
static u8 wr(cc *nm) {                  /* the whole text to a new file; 0 = done. A file that could not be written whole is deleted */
  i16 h = fs_open(nm, 1); u8 r, *x = 0, e;
  if (h < 0) return 1;
  if (me->w.lb) x = xm(TBUF * 2);
  if (x) r = put_((u8)h, 0, me->w.size, x); else { r = put_((u8)h, 0, me->w.gs, 0); if (!r) r = put_((u8)h, me->w.gs + me->w.gl, me->w.size + me->w.gl, 0); }
  e = fs_err; if (fs_close((u8)h) && !r) { r = 1; e = fs_err; } xf(x);
  if (r) { fs_unlink(nm); fs_err = e ? e : 0xD6; }
  return r;
}
static u8 save(char *nm) {              /* 0 = done; the message was shown */
  Ent *e = xm(sizeof(Ent)); u8 old = !fs_stat(nm, e), r, sm = me->o.smode; u32 t, f, z = (u32)me->w.size + me->w.nl + 3000; char *tmp = 0, *p, *b = 0; u16 at_ = e->time, d = e->date; u32 os_ = e->size; u8 a = e->attr; (void)at_; (void)d;
  xf(e);
  if (old && a & A_DIR) { say(D_ERR, "This name is a directory"); return 1; }
  if (old && a & A_RO) { say(D_ERR, "The file is read only"); return 1; }
  if (!old) { r = wr(nm); goto end; }
  p = fs_abs(nm); if (fs_df((u8)up((u8)p[0]) - '@', &t, &f)) f = 0; xf(p);
  if (sm == 1 && f < z) sm = 0;         /* there is no room for two of them */
  if (!sm) { if (f + os_ < z - 3000) { say(D_ERR, "The disk is full, nothing was written"); return 1; } r = wr(nm); goto end; }
  p = strrchr(nm, '/'); if (!p) p = strrchr(nm, ':'); { u8 n = p ? p - nm + 1 : 0; tmp = xm(n + 14); memcpy(tmp, nm, n); strcpy(tmp + n, "mcedit0.tmp"); p = tmp + n; }
  e = xm(sizeof(Ent)); for (r = '0'; r <= '9'; r++) { p[6] = r; if (fs_stat(tmp, e)) break; } xf(e);
  if (r > '9') { xf(tmp); r = wr(nm); goto end; }
  r = wr(tmp); if (r) { xf(tmp); goto end; }
  if (sm == 2) {                        /* the old one is kept as .bak */
    cc *q = basen(nm); char *y; b = xm(14); strcpy(b, q); y = strchr(b, '.'); if (y) *y = 0; strcat(b, "."); strcat(b, me->o.bext[0] ? me->o.bext : "bak");
    { u8 n = q - nm; char *z2 = xm(n + 14); memcpy(z2, nm, n); strcpy(z2 + n, b); if (!eq(z2, nm)) fs_unlink(z2); xf(z2); }
    r = fs_rename(nm, b); xf(b);
  } else r = fs_unlink(nm);
  if (!r) { cc *q = basen(nm); r = fs_rename(tmp, q); }
  if (r) { r = fs_err; strcpy(me->msg, "The text is in "); strcat(me->msg, basen(tmp)); xf(tmp); me_dlg(D_ERR, 0); return r; }
  xf(tmp);
end:
  if (!r && a & A_HID && old) fs_setattr(nm, a, 0, 0);
  if (r) { saye(nm); return 1; }
  return 0;
}
static void setname(char *nm) { strncpy(me->w.name, nm, 69); me->w.name[69] = 0; me->w.lang = hlang(me->w.name); OP(O_SET, 0, 0, 0); }
static u8 saveas(void) {
  char *p; Ent *e; u8 r, lb;
  strcpy(me->in, me->w.name); me->lbn = 9;
  if (me_dlg(D_SAVEAS, 0) || !me->in[0]) return 1;
  p = fs_abs(me->in); if (strlen(p) > 69) { xf(p); say(D_ERR, "The name is too long"); return 1; }
  e = xm(sizeof(Ent)); r = !fs_stat(p, e); xf(e);
  if (r && !eq(p, me->w.name)) { strcpy(me->msg, "A file with this name already exists: "); strcat(me->msg, basen(p)); if (me_dlg(D_EXIST, 0)) { xf(p); return 1; } }
  if (newdir(p, 2)) { strcpy(me->msg, "No such directory. Create it?"); if (me_dlg(D_SAVE, 0) || newdir(p, 3)) { xf(p); return 1; } }
  lb = me->w.lb; if (me->lbn != 9) me->w.lb = me->lbn;
  r = save(p); if (!r) { me->w.mod = 0; setname(p); } else me->w.lb = lb;
  xf(p); return r;
}
static u8 savet(u8 ask) {               /* F2. 0 = saved */
  if (!me->w.name[0]) return saveas();
  if (ask && me->o.conf) { strcpy(me->msg, "Confirm save file: \""); strcat(me->msg, basen(me->w.name)); strcat(me->msg, "\""); if (me_dlg(D_SAVE, 0)) return 1; }
  if (save(me->w.name)) return 1;
  me->w.mod = 0; OP(O_SET, 0, 0, 0); return 0;
}
/* mcedit.pos: where the cursor was in the last files, the newest first: line;name */
static void posls(Vec *v) { char *t = own(fpos), *l; Str *s = str_open(t, 0); xf(t); vec_init(v); if (!s) return; while ((l = sgets_(s)) != 0) if (strchr(l, ';') && v->n < 30) vec_add(v, l); else xf(l); str_close(s); }
static void possv(void) {
  Vec v; Str *s; char *t; u16 i; if (!me->o.savp || !me->w.name[0]) return;
  posls(&v); t = own(fpos); s = str_open(t, 1); xf(t);
  if (s) { char n[12]; ltoa10((i32)me->w.cl + 1, n); sputn(s, n, strlen(n)); sputc(s, ';'); sputn(s, me->w.name, strlen(me->w.name)); sputc(s, '\n');
    for (i = 0; i < v.n; i++) { char *q = strchr(v.v[i], ';') + 1; if (!eq(q, me->w.name)) { sputn(s, v.v[i], strlen(v.v[i])); sputc(s, '\n'); } } str_close(s); }
  vec_free(&v);
}
static u8 room(void) { return heap_free() > 1800; }
static u8 fresh(void) {                 /* a new window with an empty text; the present one goes into the list. 1 = done */
  Win *k;
  if (me->w.ns) {
    if (me->nw >= NWIN - 1 || !room() || !(k = xkeep(xm(sizeof(Win))))) { say(D_ERR, "Too many files are open"); return 0; }
    memcpy(k, &me->w, sizeof(Win)); me->wl[me->nw++] = k;
  }
  if (OP(O_NEW, 0, 0, 0)) return 1;
  if (me->nw) { k = me->wl[--me->nw]; memcpy(&me->w, k, sizeof(Win)); xf(k); OP(O_SET, 0, 0, 0); }
  say(D_ERR, "There is no memory for another file"); return 0;
}
static void drop(void) {                /* the present window goes away, the last one of the list comes */
  Win *k; OP(O_FREE, 0, 0, 0); me->w.ns = 0;
  if (me->nw) { k = me->wl[--me->nw]; memcpy(&me->w, k, sizeof(Win)); xf(k); OP(O_SET, 0, 0, 0); }
}
static u8 cur_(char *p) {               /* the file is open already: its window comes. 1 = yes */
  u8 i; if (eq(p, me->w.name) && me->w.ns) return 1;
  for (i = 0; i < me->nw; i++) if (eq(p, me->wl[i]->name)) { OP(O_SWITCH, i, 0, 0); return 1; }
  return 0;
}
static u8 load(cc *nm, u16 line) {      /* line: 0 = where the cursor was the last time. 1 = done */
  char *p = fs_abs(nm); Ent *e; u8 r, x, d, h;
  if (strlen(p) > 69) { say(D_ERR, "The name is too long"); xf(p); return 0; }
  if (cur_(p)) { xf(p); goto pos_; }
  e = xm(sizeof(Ent)); x = fs_stat(p, e); d = e->attr & A_DIR; h = !x && e->size > MAXT; xf(e);
  if (!x && d) { say(D_ERR, "This is a directory"); xf(p); return 0; }
  if (x && fs_err != 0xCF) { saye(p); xf(p); return 0; }
  if (!fresh()) { xf(p); return 0; }
  if (!x) {
    r = rdfile(p, 0);
    if (r) { drop(); if (r == 1) saye(p); else say(D_ERR, h ? "The file is too big: 65000 bytes at most" : "The file does not fit into the memory"); xf(p); return 0; }
    OP(O_GOTO, 0, 0, 0);
  }
  setname(p); xf(p);
  if (!line && me->o.savp && !x) { Vec v; u16 i; posls(&v); for (i = 0; i < v.n; i++) if (eq(strchr(v.v[i], ';') + 1, me->w.name)) { line = (u16)atol_(v.v[i]); break; } vec_free(&v); }
pos_:
  if (line) { OP(O_LINE, line - 1, 0, 0); OP(O_CENT, WH0 / 2, 0, 0); }
  return 1;
}
static u8 closew(void) {                /* 1 = the person wants to stay */
  u8 r;
  if (me->w.mod) {
    me_scr(S_DRAW, 3);
    strcpy(me->msg, "File "); strcat(me->msg, me->w.name[0] ? basen(me->w.name) : "(no name)"); strcat(me->msg, " was modified.");
    r = me_dlg(D_QUIT, 0); if (r > 1) return 1;
    if (!r && savet(0)) return 1;
  }
  possv(); drop(); return 0;
}

/* ---- blocks and files ------------------------------------------------- */
static cc vmag[] = "\1\1\1\1\n";        /* a block of columns begins with this in the clip file (as the mcedit of Linux does it) */
static u8 blkout(cc *nm) {              /* the block to a file. 0 = done */
  Str *s, *c; u16 a, b; u16 k; u8 r;
  if (!OP(O_BLK, 0, 0, 0)) { say(D_ERR, "You must first highlight a block of text"); return 1; }
  a = me->w.m1; b = me->w.m2;
  s = str_open(nm, 1); if (!s) { saye(nm); return 1; }
  werr = 0;
  if (me->w.mk & 4) { sputn(s, vmag, 5); c = (Str *)me_scr(S_COLGET, 0); str_copy(c, s); str_close(c); }
  else for (; a < b; a += k) { k = b - a > TBUF ? TBUF : (u16)(b - a); OP(O_RD, a, me->tb, k); sputn(s, (cc *)me->tb, k); }
  str_close(s); r = werr; werr = 0; if (r) { fs_unlink(nm); say(D_ERR, "The file could not be written (disk full?)"); }
  return r;
}
static u8 insstr(Str *s, u8 keep) {     /* the rest of a stream goes to the cursor (s is closed); keep: the cursor stays before it. 0 = done */
  u16 c = me->w.cu, o = c; u16 n; u8 r = 0, *b;
  while ((n = sfill(s)) != 0) {
    if (n > TBUF) n = TBUF; b = (u8 *)s->buf + s->pos; memcpy(me->tb, b, n); s->pos += n;
    if (me->w.lb) { u16 i, j; for (i = j = 0; i < n; i++) if (me->tb[i] != '\r') me->tb[j++] = me->tb[i]; n = j; if (!n) continue; }
    if (!OP(O_INS, o, me->tb, n)) { r = 1; break; }
    o += n;
  }
  str_close(s); OP(O_GOTO, keep ? c : o, 0, 0); return r;
}
static u8 blkin(cc *nm) {               /* a file to the cursor */
  Str *s = str_open(nm, 0); u16 n;
  if (!s) { saye(nm); return 1; }
  n = sfill(s); if (n >= 5 && !memcmp(s->buf + s->pos, vmag, 5)) { s->pos += 5; me_scr(S_COLPUT, (u16)s); return 0; }
  return insstr(s, !me->o.after);
}

/* ---- commands of the shell ----------------------------------------------- */
static void run(char *t, Str *o) {      /* t: heap; o: where the output goes, 0: the console */
  u8 d = depth, in = interactive, lk = banklk; Src *z = src; Args p = pos, *pt = ptop; u8 pl = ptl; Str *f1 = fd[1], *f2 = fd[2];
  me->sd = d; me->sz = z; me->sp = p; me->spt = pt; me->spl = pl; me->ssl = scope_lvl; me->sin = in; me->ssub = subs;
  banklk = 0; if (o) fd[1] = o; fd[2] = o ? me->em : con;
  run_string(t); con_flush();
  fd[1] = f1; fd[2] = f2; flow = 0; banklk = lk; intr = 0; OP(O_SET, 0, 0, 0);
}
static void clean(void) {               /* after an abort in the middle of run() */
  if (!me->sz && !me->sin) return;
  subs = me->ssub; depth = me->sd; cond = 0; nocase = 0; flow = 0; interactive = me->sin; src = me->sz; pos = me->sp; ptop = me->spt; ptl = me->spl;
  while (scope_lvl > me->ssl) scope_pop();
}
static void emsg(void) {                /* what the command has complained about */
  char *l; Str *m = me->em;
  if (m->rp || m->pos || m->wp) { con_flush(); str_flush(m); str_rewind(m); l = sgets_(m); if (l && *l) { cc *q = !memcmp(l, "bash: ", 6) ? l + 6 : l; l[72] = 0; say(D_ERR, q); } xf(l); str_close(m); me->em = m = str_mem(); xkeep(m); fd[2] = m; }
}
static u8 capin(char *t, u8 keep) {     /* the output of the command t comes to the cursor */
  Str *o = str_mem(); u8 r; run(t, o); str_rewind(o); r = insstr(o, keep); emsg(); return r;
}
static void shell(void) {               /* C-o: a command, its output is on the screen */
  char *l; me_dlg(D_SHUT, 0); outs("\033[36m(an empty line: back to mcedit)\033[0m\n");
  for (;;) {
    con_flush(); if (con_x) nl(); { char p[3]; p[0] = '$'; p[1] = ' '; p[2] = 0; l = prompt_text(p); } { char *r = readline_(l, 5); xf(l); l = r; }
    if (!l) break; if (!*l || eq(l, "exit")) { xf(l); break; }
    run(l, 0); xf(l);
  }
  me_dlg(D_OPEN, 0);
}
static char *blkfile(void) { return own(fblk); }
static void sortb(void) {
  char *f, *t; Sb b;
  if (!OP(O_BLK, 0, 0, 0)) { say(D_ERR, "You must first highlight a block of text"); return; }
  me->in[0] = 0; if (me_dlg(D_SORT, 0)) return;
  f = blkfile(); if (blkout(f)) { xf(f); return; }
  sb_init(&b); sb_s(&b, "sort "); sb_s(&b, me->in); sb_s(&b, " '"); sb_s(&b, f); sb_s(&b, "'"); t = sb_done(&b);
  { Str *o = str_mem(); u16 a = me->w.m1, z = me->w.m2; run(t, o); xf(t); fs_unlink(f); xf(f); str_rewind(o);
    if (status || !o->wp) { str_close(o); emsg(); return; }
    OP(O_KEY, 0, 0, 0); if (me->w.mk & 4) { OP(O_REM, 0, 0, 0); me_scr(S_COLPUT, (u16)o); } else { OP(O_GOTO, a, 0, 0); OP(O_DEL, me->w.cu, 0, z - a); insstr(o, 0); } }
}
static u8 mhead(cc *l) { return *l && !isws((u8)*l) && *l != '#' && *l != '+' && *l != '='; }
static void umenu(void) {               /* mcedit.mnu: a line "X title" and below, with blanks before them, its commands; %b the file of the block, %f the text, %w the word */
  char *t = own(fmnu), *l, *f; Str *s = str_open(t, 0); Vec v; u16 k; Sb b; u8 blk, i; u16 a, z;
  xf(t); if (!s) { say(D_ERR, "There is no mcedit.mnu beside bash.com"); return; }
  vec_init(&v); while ((l = sgets_(s)) != 0) if (mhead(l) && v.n < 40) vec_add(&v, l); else xf(l);
  str_close(s); strcpy(me->in, "User menu"); k = v.n ? me_dlg(D_PICK, &v) : 0xFFFF; vec_free(&v); if (k == 0xFFFF) return;
  t = own(fmnu); s = str_open(t, 0); xf(t); if (!s) return;
  f = blkfile(); blk = OP(O_BLK, 0, 0, 0) != 0; a = me->w.m1; z = me->w.m2;
  if (blk) { if (blkout(f)) { str_close(s); xf(f); return; } } else fs_unlink(f);
  sb_init(&b); k++;
  while ((l = sgets_(s)) != 0) {
    if (mhead(l)) k--;
    else if (!k && *l && isws((u8)*l)) { char *q = l; while (isws((u8)*q)) q++; for (; *q; q++) if (*q == '%' && q[1] == 'b') { sb_s(&b, f); q++; } else if (*q == '%' && q[1] == 'f') { sb_s(&b, me->w.name); q++; } else sb_c(&b, *q); sb_c(&b, '\n'); }
    xf(l);
  }
  str_close(s); t = sb_done(&b); s = str_mem(); run(t, s); xf(t); str_close(s); emsg(); (void)i;
  { Ent *e = xm(sizeof(Ent)); u8 x = fs_stat(f, e); u8 sz = e->size != 0; xf(e);
    if (!x && (sz || blk)) { OP(O_KEY, 0, 0, 0); if (blk) { if (me->w.mk & 4) OP(O_REM, 0, 0, 0); else { OP(O_GOTO, a, 0, 0); OP(O_DEL, me->w.cu, 0, z - a); } } blkin(f); }
    if (!x) fs_unlink(f); }
  xf(f);
}

static void wlist(void) { Vec v; u8 i; u16 k; vec_init(&v); for (i = 0; i <= me->nw; i++) { Win *x = i ? me->wl[i - 1] : &me->w; char *t = xm(74); t[0] = x->mod ? '*' : ' '; strcpy(t + 1, x->name[0] ? x->name : "(no name)"); vec_add(&v, t); } strcpy(me->in, "Open files"); k = me_dlg(D_WLIST, &v); vec_free(&v); if (k != 0xFFFF && k) OP(O_SWITCH, k - 1, 0, 0); }
static void nextw(u8 prev) {
  Win *k; u8 n = me->nw; if (!n) return;
  if (!prev) { OP(O_SWITCH, 0, 0, 0); k = me->wl[0]; memmove(me->wl, &me->wl[1], (n - 1) * 2); me->wl[n - 1] = k; }
  else { OP(O_SWITCH, n - 1, 0, 0); k = me->wl[n - 1]; memmove(&me->wl[1], me->wl, (n - 1) * 2); me->wl[0] = k; }
}
u8 BANKED(me_x)(u8 c, u16 a) {          /* 1: draw the text, 2: the line of the keys, too */
  u8 r = 1; char *t;
  me->redr = 0;
again:
  switch (c) {
  case C_HELP: me_dlg(D_HELP, 0); r = 0; break;
  case C_MENU: c = (u8)me_dlg(D_MENU, 0); r = 0; me_scr(S_DRAW, me->redr ? 3 : 0); me->redr = 0; if (c) { if (c < C_X && c != C_SCREEN && c != C_NEXT && c != C_PREV && c != C_LIT) { OP(O_CMD, c, 0, 0); if (c != C_MARK) r = 1; } else goto again; } break;
  case C_LIT: me_dlg(D_LIT, 0); r = 0; break;
  case C_SAVE: r = 0; savet(1); break;
  case C_SAVEAS: r = 0; saveas(); break;
  case C_OPEN: me->in[0] = 0; if (!me_dlg(D_LOAD, 0) && me->in[0]) { t = sdup(me->in); load(t, 0); xf(t); } break;
  case C_HIST: { Vec v; u16 k; posls(&v); if (!v.n) { vec_free(&v); break; } strcpy(me->in, "History"); for (k = 0; k < v.n; k++) { char *q = strchr(v.v[k], ';') + 1; q = sdup(q); xf(v.v[k]); v.v[k] = q; } k = me_dlg(D_WLIST, &v); if (k != 0xFFFF) load(v.v[k], 0); vec_free(&v); break; }
  case C_NEW: fresh(); break;
  case C_CLOSE: if (!closew() && !me->w.ns) me->quit = 1; break;
  case C_QUIT: while (me->w.ns) if (closew()) break; if (!me->w.ns) me->quit = 1; break;
  case C_INSF: strcpy(me->in, fclip); if (!me_dlg(D_INSF, 0) && me->in[0]) { OP(O_KEY, 0, 0, 0); t = eq(me->in, fclip) ? own(fclip) : sdup(me->in); blkin(t); xf(t); } break;
  case C_BLK: if (!OP(O_BLK, 0, 0, 0)) { say(D_ERR, "You must first highlight a block of text"); break; }
    strcpy(me->in, fclip); if (!me_dlg(D_BLK, 0) && me->in[0]) { t = eq(me->in, fclip) ? own(fclip) : sdup(me->in); blkout(t); xf(t); } break;
  case C_CCOPY: case C_CCUT: if (!OP(O_BLK, 0, 0, 0)) break; t = own(fclip); if (!blkout(t)) { OP(O_KEY, 0, 0, 0); OP(c == C_CCUT ? O_REM : O_MARK, 0, 0, 0); } xf(t); break;
  case C_CPASTE: OP(O_KEY, 0, 0, 0); t = own(fclip); { Ent *e = xm(sizeof(Ent)); u8 x = fs_stat(t, e); xf(e); if (!x) blkin(t); } xf(t); break;
  case C_ABOUT: me_dlg(D_ABOUT, 0); r = 0; break;
  case C_GOTO: me->in[0] = 0; if (!me_dlg(D_GOTO, 0) && isdg(me->in[0])) { i32 l = atol_(me->in); if (l > 65000) l = 65000; OP(O_LINE, l ? (u16)l - 1 : 0, 0, 0); OP(O_CENT, WH0 / 2, 0, l <= me->w.nl + 1); } break;
  case C_DATE: { Sb b; u8 d[6]; u8 *h = xm(6); hal_time(h); memcpy(d, h, 6); xf(h); if (!d[4]) d[4] = 1; if (!d[3]) d[3] = 1; sb_init(&b); t = sdup("%Y-%m-%d %H:%M"); date_text(t, &b, (u16)d[2] << 11 | (u16)d[1] << 5 | d[0] >> 1, (u16)d[5] << 9 | (u16)d[4] << 5 | d[3]); xf(t); t = sb_done(&b); a = strlen(t); memcpy(me->tb, t, a); xf(t); OP(O_KEY, 0, 0, 0); if (OP(O_INS, me->w.cu, me->tb, a)) OP(O_GOTO, me->w.cu + a, 0, 0); break; }
  case C_SORT: sortb(); break;
  case C_EXT: me->in[0] = 0; if (!me_dlg(D_EXT, 0) && me->in[0]) { t = sdup(me->in); { Str *o = str_mem(); run(t, o); str_rewind(o); OP(O_KEY, 0, 0, 0); insstr(o, !me->o.after); emsg(); } xf(t); } r = 3; break;
  case C_UMENU: umenu(); r = 3; break;
  case C_WLIST: wlist(); break;
  case C_NEXT: nextw(0); break;
  case C_PREV: nextw(1); break;
  case C_GEN: me_dlg(D_GEN, 0); break;
  case C_SMODE: me_dlg(D_SMODE, 0); r = 0; break;
  case C_LANG: { Vec v; u16 k; static cc *const n[] = { "Auto", "None", "BASIC", "Assembler", "Shell" }; vec_init(&v); for (k = 0; k < 5; k++) vec_add(&v, sdup(n[k])); strcpy(me->in, "Choose syntax highlighting"); k = me_dlg(D_WLIST, &v); vec_free(&v); if (k != 0xFFFF) { me->w.lang = k ? (u8)(k - 1) : hlang(me->w.name); me->o.syn = 1; OP(O_SET, 0, 0, 0); } break; }
  case C_MNUF: t = own(fmnu); load(t, 0); xf(t); break;
  case C_SCREEN: shell(); r = 3; break;
  case C_NOMEM: say(D_ERR, "The text does not fit into the memory"); break;
  case C_FREE: clean(); me_dlg(D_OPEN, 0); emsg(); r = 3; break;
  case C_LOADF: t = sdup(me->in); load(t, a); xf(t); break;
  default: r = (u8)me_y(c, a);
  }
  if (me->redr) r = 3;
  return r;
}
i16 BANKED(c_mced)(i16 n, char **v) {   /* mcedit [+line] [file[:line]]... */
  Me *m; i16 i; u16 line = 0; u8 any = 0, b[8]; Str *e2 = fd[2]; u8 rc = 0;
  if (!tty(0) || !tty(1)) return 1;
  for (i = 1; i < n; i++) if (newdir(v[i], 0)) return 1;
  if (heap_free() < sizeof(Me) + 1500) { errs(v[0], 0, "out of memory"); return 1; }
  { u8 s = (u8)seg_mc(); if (!s) { errs(v[0], 0, "needs 256 KB of memory (edit works with less)"); return 1; } seg_put(s); }
  m = xkeep(xm(sizeof(Me))); memset(m, 0, sizeof(Me)); m->up = me; me = m; m->bk = 0xFFFF;
  me_y(C_OPTS, 0); me->em = str_mem(); xkeep(me->em); 
  { u8 *h = xm(8); hal_meminfo(h); memcpy(b, h, 8); xf(h); }
  if (b[5] >= 12) me->ss = (u8)seg_get();
  me_dlg(D_OPEN, 0); fd[2] = me->em; OP(O_SET, 0, 0, 0);
  for (i = 1; i < n; i++) {
    char *t = v[i], *q; u16 l = line;
    if (*t == '+' && isdg(t[1])) { line = (u16)atol_(t + 1); continue; }
    line = 0; t = sdup(t); q = strrchr(t, ':');
    if (q && q > t + 1 && isdg(q[1])) { Ent *e = xm(sizeof(Ent)); if (fs_stat(t, e)) { *q = 0; l = (u16)atol_(q + 1); } xf(e); }
    if (load(t, l)) any = 1; xf(t);
  }
  if (!any && n < 2) any = OP(O_NEW, 0, 0, 0) != 0; if (!any) rc = 1;
  if (any && me->w.ns) { me_scr(S_DRAW, 3); me_scr(S_LOOP, 0); }
  me_dlg(D_SHUT, 0); fd[2] = e2; me = m;
  while (me->nw) xf(me->wl[--me->nw]); while (me->nm) xf(me->mp[--me->nm]); while (me->nj) xf(me->jv[--me->nj]);
  if (me->ss) seg_put(me->ss); str_close(me->em); me = m->up; xf(m); intr = 0;
  return rc;
}
#endif
