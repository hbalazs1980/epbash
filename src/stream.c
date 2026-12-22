/* buffered streams: console, files, memory (pipes), null */
#include "sh.h"
Str *fd[10]; Str *con; static Str *all;
u8 con_x, lastnl;
static char cb[84]; static u8 cbn;      /* console output buffer */
static u8 csi; static u16 cpar[2]; static u8 cpn;

static void cflush1(void) { if (cbn) { con_write(cb, cbn); cbn = 0; } }
static void cb1(char c) { if (cbn >= 80) cflush1(); cb[cbn++] = c; }
static void ink(u8 n) { cb1(27); cb1('I'); cb1(n); }
void con_flush(void) { cflush1(); }

/* console: tabs, LF -> CR LF, a part of the ANSI escape sequences */
static void conc(char c) {
  u8 a, b, i;
#ifdef HOST
  cb1(c); if (c == '\n') { con_x = 0; cflush1(); } else con_x++;
  return;
#endif
  if (csi) {
    if (csi == 1) {
      if (c == '[') { csi = 2; cpar[0] = cpar[1] = 0; cpn = 0; } else csi = 0;
      return;
    }
    if (isdg(c)) { cpar[cpn] = cpar[cpn] * 10 + (c - '0'); return; }
    a = (u8)cpar[0]; b = (u8)cpar[1];
    if (c == ';' || c == 'm') {
      if (c == ';' && !cpn) { cpn = 1; return; }
      csi = c == 'm' ? 0 : 2;
      for (i = 0; i <= cpn; i++) {
        a = (u8)cpar[i];
        if (a == 0 || a == 37 || a == 39) ink(1);
        else if (a == 32) ink(3);
        else if (a == 34 || a == 36) ink(5);
        else if (a == 31 || a == 33 || a == 35 || a == 7) ink(7);
      }
      cpar[1] = 0;
      return;
    }
    csi = 0;
    if (c == 'J') { cb1(26); con_x = 0; }
    else if (c == 'K') cb1(25);
    else if (c == 'H') { cb1(27); cb1('='); cb1(32 + (a ? a : 1)); cb1(32 + (b ? b : 1)); con_x = b ? b - 1 : 0; }
    else if (c == 'A' || c == 'B' || c == 'C' || c == 'D') {
      if (!a) a = 1;
      while (a--) { cb1(c == 'A' ? 11 : c == 'B' ? 22 : c == 'C' ? 9 : 8); if (c == 'C') con_x++; if (c == 'D') con_x--; }
    }
    return;
  }
  switch (c) {
  case 27: csi = 1; return;
  case '\n': cb1(13); cb1(10); con_x = 0; cflush1(); chkint(); return;
  case '\r': cb1(13); con_x = 0; return;
  case '\t': do conc(' '); while (con_x & 7); return;
  case 8: if (con_x) { cb1(8); con_x--; } return;
  case 7: return;
  case 12: cb1(26); con_x = 0; return;
  }
  if ((u8)c < 32) return;
  cb1(c);
  if (++con_x >= 80) con_x = 0;
}

static Str *mk(u8 type) {
  Str *s = xm(sizeof(Str));
  memset(s, 0, sizeof(Str));
  s->type = type; s->refs = 1; s->spill = -1;
  s->next = all; all = s;
  return s;
}
void str_init(void) {
  all = 0;
  con = mk(S_CON); xkeep(con); con->wr = 1;
  fd[0] = fd[1] = fd[2] = con; con->refs = 200;
}
#ifdef HOST
u8 tty(u8 f) { return 0; }
#else
u8 tty(u8 f) { return fd[f] && fd[f]->type == S_CON; }
#endif
Str *str_open(cc *path, u8 mode) {
  Str *s; i16 h;
  if (eq(path, "/dev/null")) { s = mk(S_NUL); s->wr = mode; return s; }
  if (eq(path, "/dev/tty")) { con->refs = 200; return con; }
  h = fs_open(path, mode);
  if (h < 0) return 0;
  s = mk(S_FILE); s->h = (u8)h; s->wr = mode != 0;
  s->buf = xm(BUFSZ);
  return s;
}
Str *str_mem(void) { Str *s = mk(S_MEM); s->wr = 1; s->buf = xm(BUFSZ); return s; }
Str *str_text(cc *t) { Str *s = str_mem(); while (*t) sputc(s, *t++); str_rewind(s); return s; }

/* the memory of a pipe: RAM segments; when they run out, a scratch file */
static void mem_io(Str *s, u32 off, u8 wr) {
  u8 sg = (u8)(off >> 14); u8 *ns; u16 g; char t[14];
  if (wr && sg >= s->nseg && s->spill < 0) {
    g = seg_get();
    if (g) {
      ns = xm(s->nseg + 1);
      if (s->segs) { memcpy(ns, s->segs, s->nseg); xf(s->segs); }
      s->segs = ns; ns[s->nseg++] = (u8)g;
    } else {
      strcpy(t, "bash0.tmp");
      do { s->spill = fs_open(t, 3); } while (s->spill < 0 && t[4]++ < '7');
      if (s->spill < 0) { errs("pipe", 0, "out of memory"); sh_abort(1); }
    }
  }
  if (sg < s->nseg) {
    if (wr) far_wr(s->segs[sg], (u16)off & 0x3FFF, s->buf, BUFSZ);
    else far_rd(s->segs[sg], (u16)off & 0x3FFF, s->buf, BUFSZ);
  } else {
    fs_seek((u8)s->spill, off - ((u32)s->nseg << 14));
    if (wr) { if (fs_write((u8)s->spill, s->buf, BUFSZ) != BUFSZ) { errfs("pipe", 0); sh_abort(1); } }
    else fs_read((u8)s->spill, s->buf, BUFSZ);
  }
}
void str_flush(Str *s) {
  if (s->type == S_CON) { cflush1(); return; }
  if (!s->wr || !s->pos) return;
  if (s->type == S_FILE) {
    if (fs_write(s->h, s->buf, s->pos) != (i16)s->pos) { s->pos = 0; s->wr = 0; errfs("write error", 0); sh_abort(1); }
    s->pos = 0;
  }
}
void str_rewind(Str *s) {
  if (s->type != S_MEM) return;
  if (s->nseg || s->spill >= 0) { if (s->pos) mem_io(s, s->wp, 1); s->wp += s->pos; s->pos = s->len = 0; }
  else { s->len = s->pos; s->wp = s->rp = s->pos; s->pos = 0; }
  s->wr = 0;
}
static void sfree(Str *s) {
  Str **q;
  for (q = &all; *q; q = &(*q)->next) if (*q == s) { *q = s->next; break; }
  while (s->nseg) seg_put(s->segs[--s->nseg]);
  if (s->spill >= 0) fs_close((u8)s->spill);
  xf(s->segs); xf(s->buf); xf(s);
}
void str_close(Str *s) {
  u8 e = 0;
  if (!s || s == con) return;
  if (--s->refs) return;
  if (s->type == S_FILE) {
    s->refs = 1; str_flush(s); s->refs = 0;
    e = fs_close(s->h);
  }
  sfree(s);
  if (e) { fs_err = e; errfs("write error", 0); }
}
void str_abort(void) {
  Str *s, *n; u8 i;
  for (s = all; s; s = n) { n = s->next; if (s != con) { if (s->type == S_FILE) fs_close(s->h); sfree(s); } }
  for (i = 0; i < 10; i++) fd[i] = i < 3 ? con : 0;
  csi = 0; cbn = 0;
}
i16 sgetc(Str *s) {
  char *l; i16 n; u16 k;
  if (s->pos < s->len) return (u8)s->buf[s->pos++];
  if (s->eof || s->type == S_NUL || (s->wr && s != con)) return -1;
  if (s->type == S_CON) {
    if (s->buf) { xf(s->buf); s->buf = 0; s->pos = s->len = 0; }
    con_flush();
    l = readline_(0, 0);
    if (!l) { s->pos = s->len = 0; return -1; }
    s->buf = l; s->len = strlen(l) + 1; s->pos = 0; l[s->len - 1] = '\n';
    xkeep(l);
    return (u8)s->buf[s->pos++];
  }
  chkint();
  if (s->type == S_FILE) {
    n = fs_read(s->h, s->buf, BUFSZ);
    if (n <= 0) { s->eof = 1; s->pos = s->len = 0; return -1; }
    s->len = n;
  } else {
    if (s->rp >= s->wp) { s->eof = 1; return -1; }
    mem_io(s, s->rp, 0);
    k = s->wp - s->rp > BUFSZ ? BUFSZ : (u16)(s->wp - s->rp);
    s->rp += k; s->len = k;
  }
  s->pos = 0;
  return (u8)s->buf[s->pos++];
}
void sputc(Str *s, char c) {
  if (s->type == S_CON) { conc(c); return; }
  if (s->type == S_NUL || !s->wr) return;
  s->buf[s->pos++] = c;
  if (s->pos >= BUFSZ) {
    chkint();
    if (s->type == S_FILE) str_flush(s);
    else { mem_io(s, s->wp, 1); s->wp += BUFSZ; s->pos = 0; }
  }
}
char *sgets_(Str *s) {
  Sb b; i16 c;
  c = sgetc(s); lastnl = 0;
  if (c < 0) return 0;
  sb_init(&b);
  while (c >= 0 && c != '\n') { sb_c(&b, (char)c); c = sgetc(s); }
  if (c == '\n') { lastnl = 1; if (b.n && b.p[b.n - 1] == '\r') b.n--; }
  return sb_done(&b);
}
void outc(char c) { if (fd[1]) sputc(fd[1], c); }
void outs(cc *s) { while (*s) outc(*s++); }
void nl(void) { outc('\n'); }
void outln(cc *s) { outs(s); outc('\n'); }
void outn(i32 v) { char t[12]; ltoa10(v, t); outs(t); }
void outpad(cc *s, i16 w) {
  i16 n = strlen(s);
  if (w < 0) { for (w = -w; n < w; n++) outc(' '); outs(s); }
  else { outs(s); for (; n < w; n++) outc(' '); }
}
void errs(cc *a, cc *b, cc *c) {
  Str *o = fd[1];
  fd[1] = fd[2];
  if (tty(1)) { con_flush(); if (con_x) nl(); }
  outs("bash: "); outs(a);
  if (b) { outs(": "); outs(b); }
  if (c) { outs(": "); outs(c); }
  nl();
  fd[1] = o;
}
void errfs(cc *a, cc *b) {
  char *t = xm(66);
  fs_errstr(fs_err, t);
  errs(a, b, t);
  xf(t);
}
