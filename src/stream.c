/* buffered streams: console, files, memory (pipes), null */
#include "sh.h"
Str *fd[10]; Str *con, *strs;
u8 con_x, lastnl, werr;                 /* werr: a file could not be written: the status of the command becomes 1 */
 extern u8 csi;
static char cb[84]; static u8 cbn;      /* console output buffer */
#ifdef HOST
#define scr_out(p, n) con_write(p, n)
#endif
void con_flush(void) { u8 n = cbn; cbn = 0; if (n) scr_out(cb, n); }
static void conn(cc *p, u16 n) {        /* (con_x is right only after con_flush) */
  u8 k; char c = p[n - 1];
#ifdef HOST
  u16 i; for (i = 0; i < n; i++) if (p[i] == '\n') con_x = 0; else con_x++;
#endif
  while (n) {
    k = 80 - cbn; if (k > n) k = (u8)n;
    memcpy(cb + cbn, p, k); p += k; n -= k; cbn += k;
    if (cbn >= 80) { con_flush(); chkint(); }
  }
  if (c == '\n') { con_flush(); chkint(); }
}

static Str *mk(u8 type) {
  Str *s = xm(sizeof(Str));
  memset(s, 0, sizeof(Str));
  s->type = type; s->refs = 1; s->spill = -1;
  s->next = strs; strs = s;
  return s;
}
void str_init(void) {
  strs = 0;
  con = mk(S_CON); xkeep(con); con->wr = 1;
  fd[0] = fd[1] = fd[2] = con; con->refs = 200;
}
#ifdef HOST
u8 tty(u8 f) { return 0; }
#else
u8 tty(u8 f) { return fd[f] && fd[f]->type == S_CON; }
#endif
#ifndef HOST
extern u8 busyh;
#endif
Str *str_open(cc *path, u8 mode) {
  Str *s; i16 h;
  if (eq(path, "/dev/null")) { s = mk(S_NUL); s->wr = mode; return s; }
  if (eq(path, "/dev/tty")) { con->refs = 200; return con; }
  h = fs_open(path, mode);
#ifndef HOST
  if (h < 0 && mode == 2 && fs_err == FE_OPEN) for (s = strs; s; s = s->next) if (s->type == S_FILE && s->wr && s->h == busyh) { s->refs++; return s; }     /* >> to a file which is already open: together */
#endif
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
      do { s->spill = fs_open(t, 3); } while (s->spill < 0 && t[4]++ < '9');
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
  if (s->type == S_CON) { con_flush(); return; }
  if (!s->wr || !s->pos) return;
  if (s->type == S_FILE) {
    if (s->eof || fs_write(s->h, s->buf, s->pos) != (i16)s->pos) { if (!s->eof) errfs("write error", 0); s->eof = 1; werr = 1; }     /* (once; the rest is thrown away) */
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
  for (q = &strs; *q; q = &(*q)->next) if (*q == s) { *q = s->next; break; }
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
  if (e) { werr = 1; fs_err = e; errfs("write error", 0); }
}
Str *str_mark(void) { return strs; }
void str_drop(Str *m) {                 /* closes what was opened since the mark */
  Str *s, *n;
  for (s = strs; s && s != m; s = n) { n = s->next; if (s != con) { if (s->type == S_FILE) { str_flush(s); fs_close(s->h); } sfree(s); } }
}
void str_abort(void) {
  Str *s, *n; u8 i;
  for (s = strs; s; s = n) { n = s->next; if (s != con) { if (s->type == S_FILE) { str_flush(s); fs_close(s->h); } sfree(s); } }
  for (i = 0; i < 10; i++) fd[i] = i < 3 ? con : 0;
#ifndef HOST
  csi = 0;
#endif
  cbn = 0;
}
#ifdef HOST
static u16 lfscan(cc *p, u16 n) { u16 i; for (i = 0; i < n; i++) if (p[i] == '\n') break; return i; }
#else
u16 lfscan(cc *p, u16 n);
#endif
/* the next block of input: the number of bytes at s->buf + s->pos (0 = eof) */
u16 sfill(Str *s) {
  char *l; i16 n; u16 k;
  if (s->pos < s->len) return s->len - s->pos;
  if (s->eof || s->type == S_NUL || (s->wr && s != con)) return 0;
  if (s->type == S_CON) {
    if (s->buf) { xf(s->buf); s->buf = 0; s->pos = s->len = 0; }
    con_flush();
    l = readline_(0, 0);
    if (!l) { s->pos = s->len = 0; return 0; }
    s->buf = l; s->len = strlen(l) + 1; s->pos = 0; l[s->len - 1] = '\n';
    xkeep(l);
    return s->len;
  }
  chkint();
  if (tr_pend && !(src && src->st == s)) return 0;      /* Ctrl-C with a trap: the command ends */
  if (s->type == S_FILE) {
    n = fs_read(s->h, s->buf, BUFSZ);
    if (n <= 0) { s->eof = 1; s->pos = s->len = 0; return 0; }
    s->len = n;
  } else {
    if (s->rp >= s->wp) { s->eof = 1; return 0; }
    mem_io(s, s->rp, 0);
    k = s->wp - s->rp > BUFSZ ? BUFSZ : (u16)(s->wp - s->rp);
    s->rp += k; s->len = k;
  }
  s->pos = 0;
  return s->len;
}
i16 sgetc(Str *s) {
  if (s->pos >= s->len && !sfill(s)) return -1;
  return (u8)s->buf[s->pos++];
}
static void full(Str *s) {
  chkint();
  if (s->type == S_FILE) str_flush(s);
  else { mem_io(s, s->wp, 1); s->wp += BUFSZ; s->pos = 0; }
}
void sputc(Str *s, char c) {
#ifdef HOST
  if (s->type == S_CON) { conn(&c, 1); return; }
#endif
  if (s->type == S_CON) { if (cbn < 79 && c != '\n') cb[cbn++] = c; else conn(&c, 1); return; }
  if (s->type == S_NUL || !s->wr) return;
  s->buf[s->pos++] = c;
  if (s->pos >= BUFSZ) full(s);
}
void sputn(Str *s, cc *p, u16 n) {
  u16 k;
  if (s->type == S_CON) {
    if (n) conn(p, n);
    return;
  }
  if (s->type == S_NUL || !s->wr) return;
  while (n) {
    k = BUFSZ - s->pos; if (k > n) k = n;
    memcpy(s->buf + s->pos, p, k); p += k; n -= k; s->pos += k;
    if (s->pos >= BUFSZ) full(s);
  }
}
void str_copy(Str *s, Str *d) { u16 n; while ((n = sfill(s)) != 0) { sputn(d, s->buf + s->pos, n); s->pos += n; } }
char *sgets_(Str *s) {
  Sb b; u16 n, k;
  lastnl = 0;
  n = sfill(s);
  if (!n) return 0;
  sb_init(&b);
  do {
    k = lfscan(s->buf + s->pos, n);
    sb_sn(&b, s->buf + s->pos, k);
    s->pos += k;
    if (k < n) { s->pos++; lastnl = 1; if (b.n && b.p[b.n - 1] == '\r') b.n--; break; }
  } while ((n = sfill(s)) != 0);
  return sb_done(&b);
}
void outc(char c) { if (fd[1]) sputc(fd[1], c); }
void outs(cc *s) { if (fd[1]) sputn(fd[1], s, strlen(s)); }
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
