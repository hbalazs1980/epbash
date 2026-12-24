/* the everyday built-in commands: in the bank of the line editor and the screen, which is always in memory */
#include "sh.h"
#ifndef HOST
#include "hal.h"
#endif
#define B(x) i16 BANKED(x)(i16 n, char **v)
static i16 usage(char **v, cc *u) { errs("usage", v[0], u); return 2; }
B(c_true) { (void)n; (void)v; return 0; }
B(c_false) { (void)n; (void)v; return 1; }
B(c_echo) {
  i16 i = 1; u8 e = 0, nn = 0; char *p, *t;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    for (p = v[i] + 1; *p == 'n' || *p == 'e' || *p == 'E'; p++) ;
    if (*p) break;
    for (p = v[i] + 1; *p; p++) { if (*p == 'n') nn = 1; else e = *p == 'e'; }
  }
  esc_stop = 0;
  for (; i < n; i++) {
    if (e) { t = esc_text(v[i], 0); outs(t); xf(t); if (esc_stop) return 0; } else outs(v[i]);
    if (i + 1 < n) outc(' ');
  }
  if (!nn) nl();
  return 0;
}
B(c_cd) {
  cc *d = n > 1 ? v[1] : vgets("HOME"); char *t = xm(80); u8 pr = 0;
  if (eq(d, "-")) { d = vgets("OLDPWD"); pr = 1; if (!*d) { xf(t); errs("cd", 0, "OLDPWD not set"); return 1; } }
  fs_getcwd(t);
  if (*d && fs_chdir(d)) { xf(t); errfs("cd", d); return 1; }
  var_set("OLDPWD", t); fs_getcwd(t); var_set("PWD", t);
  if (pr) outln(t);
  xf(t);
  return 0;
}
B(c_pwd) { char *t = xm(80); (void)n; (void)v; fs_getcwd(t); outln(t); xf(t); return 0; }
B(c_exit) { status = n > 1 ? (u8)atol_(v[1]) : status; flow = FL_EXIT; return status; }
B(c_return) { status = n > 1 ? (u8)atol_(v[1]) : status; flow = FL_RET; return status; }
B(c_break) { flow = v[0][0] == 'b' ? FL_BRK : FL_CONT; flown = n > 1 ? (i16)atol_(v[1]) : 1; return 0; }
B(c_shift) {
  u16 k = n > 1 ? (u16)atol_(v[1]) : 1, i;
  if (k > pos.n) return 1;
  for (i = 0; i < k; i++) if (pos.own) xf(pos.v[i]);
  for (i = k; i <= pos.n; i++) pos.v[i - k] = pos.v[i];
  pos.n -= k; pos_top();
  return 0;
}
B(c_read) {
  i16 i = 1, c, max = -1; u8 raw = 0, sil = 0, w; char *pr = 0, *arr = 0, *s, *p, *e; Sb b; i16 k = 0; cc *ifs; char *q; char delim = '\n'; u8 esc;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++)
    for (p = v[i] + 1; *p; p++) {
      if (*p == 'r') raw = 1; else if (*p == 's') sil = 1;
      else if (strchr("panudt", *p)) {
        char o = *p; char *a = p[1] ? p + 1 : i + 1 < n ? v[++i] : "";
        if (o == 'p') pr = a; else if (o == 'a') arr = a; else if (o == 'n') max = (i16)atol_(a); else if (o == 'd') delim = *a;
        break;
      } else { errs("read", v[i], "invalid option"); return 2; }
    }
  sb_init(&b);
  if (tty(0) && max < 0) {
    con_flush();
    s = readline_(pr, sil ? 2 : 0);
    if (!s) return 1;
    sb_s(&b, s); xf(s); c = '\n';
  } else {
    if (tty(0)) { if (pr) { Str *o = fd[1]; fd[1] = con; outs(pr); fd[1] = o; } con_flush(); }
    for (;;) {
      if (tty(0)) { c = con_key(); if (c == 13) c = '\n'; if (c != '\n' && !sil) { sputc(con, (char)c); con_flush(); } }
      else c = sgetc(fd[0]);
      if (c < 0 || c == (u8)delim) break;
      if (c == '\r' && delim == '\n') continue;
      if (c == '\\' && !raw) { c = tty(0) ? con_key() : sgetc(fd[0]); if (c == '\n') continue; if (c < 0) break; sb_c(&b, 1); }
      sb_c(&b, (char)c);
      if (max > 0 && !--max) break;
    }
  }
  s = sb_done(&b);
  { Var *x = var_find("IFS"); ifs = x && x->val ? x->val : " \t\n"; }
  p = s;
  if (i >= n && !arr) { for (p = q = s; *p; p++) if (*p != 1) *q++ = *p; *q = 0; var_set("REPLY", s); }
  else {
    if (arr) { Var *x = var_make(arr); var_clear(x); x->fl |= VF_ARR; }
    while (*p && isws((u8)*p) && strchr(ifs, *p)) p++;
    for (; arr ? *p != 0 : i < n; i++) {
      w = arr || i + 1 < n;             /* a single word, or the rest */
      e = p;
      if (w) { esc = 0; while (*e && (esc || !strchr(ifs, *e))) { esc = *e == 1; e++; } }
      else {
        cc *z; e = p + strlen(p);
        while (e > p && isws((u8)e[-1]) && strchr(ifs, e[-1])) e--;
        /* one trailing separator goes too */
        for (z = p; z < e && !strchr(ifs, *z); z++) ;
        if (z + 1 == e && !isws((u8)*z)) e--;
      }
      { char sv = *e; char *t, *g; cc *y; *e = 0; t = sdup(p); *e = sv;
        for (y = g = t; *y; y++) if (*y != 1) *g++ = *y;
        *g = 0;
        if (arr) var_seti(arr, k++, t); else var_set(v[i], t);
        xf(t); }
      p = e;
      if (w && *p) {
        while (*p && isws((u8)*p) && strchr(ifs, *p)) p++;
        if (*p && !isws((u8)*p) && strchr(ifs, *p)) { p++; while (*p && isws((u8)*p) && strchr(ifs, *p)) p++; }
      }
    }
  }
  xf(s);
  return c < 0;
}
B(c_printf) {
  char *t; i16 i = 1, k = 0;
  if (n > 2 && eq(v[1], "-v")) { i = 3; k = 2; }
  if (i < n && eq(v[i], "--")) i++;
  if (i >= n) return usage(v, "[-v var] format [arguments]");
  t = fmt_printf(v[i], v + i + 1, n - i - 1);
  if (k) var_set(v[2], t); else outs(t);
  xf(t);
  return status ? 1 : 0;
}
/* the prompt */
char *BANKED(prompt_text)(cc *ps) {
  Sb b; char *e, *t; char c, f[10];
  sb_init(&b); t = xm(80);
  while ((c = *ps++) != 0) {
    if (c != '\\' || !*ps) { sb_c(&b, c); continue; }
    c = *ps++;
    switch (c) {
    case 'w': case 'W': {
      u16 l; cc *h = vgets("HOME");
      fs_getcwd(t); l = strlen(h);
      if (c == 'W') sb_s(&b, eq(t, h) ? "~" : basen(t));
      else if (l > 3 && !strncmp(t, h, l) && (!t[l] || t[l] == '/')) { sb_c(&b, '~'); sb_s(&b, t + l); }
      else sb_s(&b, t);
      break; }
    case 'u': e = (char *)vgets("USER"); sb_s(&b, *e ? e : "ep"); break;
    case 'h': case 'H': sb_s(&b, vgets("HOSTNAME")); break;
    case 's': sb_s(&b, "bash"); break;
    case 't': strcpy(f, "%T"); date_text(f, &b, 0, 0xFFFF); break;
    case 'A': strcpy(f, "%R"); date_text(f, &b, 0, 0xFFFF); break;
    case 'd': strcpy(f, "%a %b %d"); date_text(f, &b, 0, 0xFFFF); break;
    case 'v': sb_s(&b, "1.0"); break;
    case '$': sb_c(&b, '$'); break;
    case 'n': sb_c(&b, '\n'); break;
    case 'e': sb_c(&b, 27); break;
    case '[': case ']': break;
    case '\\': sb_c(&b, '\\'); break;
    default: sb_c(&b, '\\'); sb_c(&b, c);
    }
  }
  xf(t);
  t = sb_done(&b);
  if (!strchr(t, '$') && !strchr(t, '`') && !strchr(t, '\\')) return t;
  e = expand1(t, X_HERE); xf(t);
  return e;
}
#ifndef HOST
void BANKED(cwd_)(u8 d, char *b) {       /* the current directory of a drive: a:/dir */
  char *q;
  b[0] = 'a' - 1 + d; b[1] = ':'; b[2] = '/'; b[3] = 0;
  fr.bc = (u16)d << 8; if (fish(3)) return;
  far_rd(0xFF, fr.hl & 0x3FFF, b + 3, 66);
  b[69] = 0;
  for (q = b + 3; *q; q++) if (*q == BS) *q = '/'; else *q = lo(*q);
}
void BANKED(fs_getcwd)(char *b) { cwd_(FV(71), b); }
#endif
