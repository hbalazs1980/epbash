/* saved IS-BASIC programs as text, like the LIST of the BASIC: baslist, less, grep, mc F3 */
#include "sh.h"
#ifdef HOST
#define b_isbas isbas
#define b_bas_list bas_list
#endif
static cc kws[] = "ALLOCATE ASK AUTO CALL CAPTURE CASE CAUSE CLEAR CLOSE CODE CONTINUE COPY DATA DEF DEF DELETE DIM DISPLAY DO CHAIN EDIT ELSE ELSE_IF END END_DEF END_HANDLER END_IF END_SELECT END_WHEN "
  "ENVELOPE EXIT FOR GOSUB GOTO GRAPHICS HANDLER IMAGE IF IF INPUT LET LINE LIST LOAD LOOP MERGE NEW NEXT NUMERIC OPEN OPTION OK OUT PLOT POKE SPOKE PRINT PROGRAM RANDOMIZE READ REDIRECT REM RENUMBER "
  "RESTORE RETRY RETURN RUN SAVE SELECT SET SOUND START STOP INFO STRING TEXT TOGGLE TRACE TYPE VERIFY WHEN ! LLIST LPRINT EXT GET FLUSH LOOK PING DATE TIME WAIT ON ";
static cc ops[] = "\"#$%&'()*+,-./:;<=>";      /* the tokens 2 ... 14h, then */
static cc ops2[] = "<><=>=[ \\ ] ^ ";
static Sb o;
static void och(u8 c) { sb_c(&o, c < 32 || c > 126 ? '.' : (char)c); }
static void num(u8 *p) {                /* 5 bytes BCD (the last one is the first digit), 40h + exponent */
  char d[11], t[8]; u8 i, n = 10; i16 e = (i16)p[5] - 0x40;
  if (p[5] == 0x7F) { ltoa10((i16)(p[0] | (u16)p[1] << 8), t); sb_s(&o, t); return; }      /* a whole number */
  for (i = 0; i < 5; i++) { d[i * 2] = '0' + (p[4 - i] >> 4); d[i * 2 + 1] = '0' + (p[4 - i] & 15); }
  while (n && d[n - 1] == '0') n--;
  if (!n) { sb_c(&o, '0'); return; }
  if (e >= 0 && e < 10) {
    for (i = 0; i < n || i <= e; i++) { if (i == e + 1) sb_c(&o, '.'); sb_c(&o, i < n ? d[i] : '0'); }
    return;
  }
  if (e < 0 && n - 1 - e <= 10) { sb_c(&o, '.'); while (++e) sb_c(&o, '0'); sb_sn(&o, d, n); return; }
  sb_c(&o, d[0]); if (n > 1) { sb_c(&o, '.'); sb_sn(&o, d + 1, n - 1); }
  sb_c(&o, 'E'); if (e < 0) { sb_c(&o, '-'); e = -e; }
  if (e < 10) sb_c(&o, '0'); ltoa10(e, t); sb_s(&o, t);
}
static void line(u8 *p, u8 *z) {        /* number, indentation, tokens; z: the end */
  char t[8]; u8 c, n, w = 0, i; cc *k;  /* w: a space is needed before the next word */
  sb_init(&o);
  ltoa10(p[0] | (u16)p[1] << 8, t); for (n = strlen(t); n < 5; n++) sb_c(&o, ' ');
  sb_s(&o, t); sb_c(&o, ' ');
  for (n = p[2]; n && n < 30; n--) sb_s(&o, "  ");
  for (p += 3; p < z && (c = *p++) != 0; ) {
    n = c & 31;
    if (c < 0x20) {
      if (c == 1) { if (w) sb_c(&o, ' '); sb_c(&o, '!'); goto raw; }
      if (c == 3 && w) sb_c(&o, ' ');   /* # */
      if (c <= 0x14) sb_c(&o, ops[c - 2]);
      else if (c < 0x1C) { k = ops2 + (c - 0x15) * 2; sb_c(&o, *k); if (k[1] != ' ') sb_c(&o, k[1]); }
      w = c == 9;
      continue;
    }
    if (w) sb_c(&o, ' ');
    w = 1;
    if (c < 0x60) { while (n-- && p < z) och(*p++); continue; }         /* a name or a word */
    if (c < 0x80) {                     /* a statement */
      if (p >= z) break;
      c = *p++; k = kws;
      for (i = c; i && *k; k++) if (*k == ' ') i--;
      if (!*k) { sb_c(&o, '?'); continue; }
      for (; *k != ' '; k++) sb_c(&o, *k == '_' ? ' ' : *k);
      if (c == 0x0C || c == 0x24 || c == 0x3D || c == 0x51) goto raw;       /* DATA, IMAGE, REM, ! */
      sb_c(&o, ' '); w = 0; continue;
    }
    if (c < 0xA0) {
      n = *p++; sb_c(&o, '"');
      while (n-- && p < z) { if (*p == '"') sb_c(&o, '"'); och(*p++); }
      sb_c(&o, '"'); continue;
    }
    if (p + n > z) break;
    if (n == 6) num(p); else if (n == 2) { ltoa10(p[0] | (u16)p[1] << 8, t); sb_s(&o, t); } else sb_c(&o, '?');
    p += n;
  }
  return;
raw:
  while (p < z && *p) och(*p++);
}
static u8 get(Str *s, u8 *b, u16 n) { i16 c; while (n--) { c = sgetc(s); if (c < 0) return 1; *b++ = (u8)c; } return 0; }
/* s stands at its beginning: is it a BASIC program? */
u8 BANKED(isbas)(Str *s) { return (s->type == S_FILE || s->type == S_MEM) && !s->pos && sfill(s) > 15 && !s->buf[0] && (s->buf[1] == 4 || s->buf[1] == 3) && (s->buf[5] | s->buf[6] | s->buf[7]) == 0; }
/* the listing of s goes to d. 1: the file is damaged */
u8 BANKED(bas_list)(Str *s, Str *d) {
  u8 *b = xm(260), n; char t[8]; u8 r = 0, many = 0; u16 left; char *q;
  if (s->buf[1] == 3) { get(s, b, 16); many = 1; }
  for (;;) {
    if (get(s, b, 16) || b[0] || b[1] != 4) { r = !many; break; }
    left = b[2] | (u16)b[3] << 8;
    if (many) { ltoa10(b[4], t); sputn(d, "! program ", 10); sputn(d, t, strlen(t)); sputc(d, '\n'); }
    while (left && !get(s, b, 1) && (n = b[0]) != 0) {
      chkint();
      if (n < 5 || n > left || get(s, b, n - 1)) { r = 1; goto end; }
      left -= n;
      line(b, b + n - 1); while (o.n && o.p[o.n - 1] == ' ') o.n--;
      sb_c(&o, '\n'); q = o.p; sputn(d, q, o.n); xf(q);
      if (d->eof && d->wp > 800) goto end;      /* (qv.c: only the beginning) */
    }
    if (!many) { if (left != 1) r = 1; break; }
    if (left) left--; while (left--) sgetc(s);
  }
end:
  xf(b);
  return r;
}
/* a stream with the listing instead of s, if s is a BASIC program */
Str *BANKED(bas_str)(Str *s) {
  Str *m;
  if (!b_isbas(s)) return s;
  m = str_mem(); b_bas_list(s, m); str_close(s); str_rewind(m);
  return m;
}
i16 BANKED(c_baslist)(i16 n, char **v) {
  i16 i, st = 0; Str *s;
  if (n < 2) { outln("usage: baslist program.bas ..."); return 2; }
  for (i = 1; i < n; i++) {
    s = str_open(v[i], 0);
    if (!s) { errfs(v[0], v[i]); st = 1; continue; }
    if (!b_isbas(s)) { errs(v[0], v[i], "not a saved BASIC program"); st = 1; }
    else { if (n > 2) { outs("! "); outln(v[i]); } if (b_bas_list(s, fd[1])) { errs(v[0], v[i], "damaged file"); st = 1; } }
    str_close(s);
  }
  return st;
}
#ifndef HOST
/* The BASIC reads a listing only with CR at the ends of the lines; edit, echo and EPVI (a new file) write LF alone: made CR LF first. */
void BANKED(crlf)(cc *p) {
  Str *s = str_open(p, 0), *o; i16 c, l = 0; char *t;
  if (!s) return;
  c = sgetc(s);
  if (c != ' ' && !isdg((u8)c)) { str_close(s); return; }     /* (a saved program) */
  while ((c = sgetc(s)) >= 0 && c != '\n' && c != '\r') ;
  str_close(s);
  if (c != '\n') return;
  t = xm(strlen(p) + 13); strcpy(t, p); strcpy((char *)basen(t), "basic.tmp");
  s = str_open(p, 0); o = str_open(t, 1); werr = 0;
  if (s && o) {
    while ((c = sgetc(s)) >= 0) { if (c == '\n' && l != '\r') sputc(o, '\r'); sputc(o, l = c); }
    if (l != '\n') sputn(o, "\r\n", 2);
    str_close(o); o = 0; str_close(s); s = 0;
    if (werr || fs_unlink(p)) fs_unlink(t); else fs_rename(t, basen(p));
  }
  str_close(s); str_close(o); xf(t);
}
#endif
