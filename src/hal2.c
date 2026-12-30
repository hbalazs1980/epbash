/* the rarely used half of the hal (a code bank) */
#include "sh.h"
#include "hal.h"
#ifndef HOST
extern Str *strs; extern Fh *fh[12]; extern u8 selfm[48], bankseg[NBK]; void bank_load(u8 b); extern u8 selfgone;
/* after an error: closes the files which belong to no stream (a copy, zip ...) */
void BANKED(fs_sweep)(void) {
  u8 h; Str *s;
  for (h = 0; h < 12; h++) if (fh[h]) {
    for (s = strs; s; s = s->next) if ((s->type == S_FILE && s->h == h) || s->spill == h) break;
    if (!s) fs_close(h);
  }
}
/* Everything which is written so far goes to the disk, with the entries in the directory: before a program, BASIC or an EXOS command
   (it may never return), and when the shell ends (end = 1: the scratch files go).  The files stay open. */
void BANKED(fs_sync)(u8 end) {
  u8 h; Str *s; Fh *f;
  for (s = strs; s; s = s->next) if (s->type == S_FILE) str_flush(s);
  for (h = 0; h < 12; h++) if ((f = fh[h]) != 0 && f->mode) {
    if (end && f->mode == 3) { fs_close(h); continue; }
    memcpy(mf, f->m, 48); memcpy(kf, f->k, 48);
    fr.de = (u16)mf; fr.hl = (u16)kf;
    if (er(fish(13))) errfs("write error", 0);
    memcpy(f->m, mf, 0x28); flush();    /* (EXDOS goes back to the beginning of the file) */
  }
}
/* The file of mf is going to be emptied or deleted: 1 = it cannot be.  The code banks come from BASH.COM when they are needed: without
   the file all of them must be in the memory. */
u8 BANKED(gone)(void) {
  u8 b;
  if (mf[7] == selfm[7] && !memcmp(mf + 0x22, selfm + 0x21, 2)) {
    for (b = 1; b < NBK; b++) if (!bankseg[b]) {
      fr.de = (u16)pb; exos(20);
      if (!pb[1]) { fs_err = FE_OPEN; return 1; }
      bank_load(b);
    }
    selfgone = 1;
  }
  return busy();
}
u8 BANKED(fs_unlink)(cc *p) {
  if (look1(p) || gone()) return 1;
  fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(8))) return 1;
  flush(); return 0;
}
void BANKED(hal_meminfo)(u8 *b) { fr.de = (u16)pb; exos(20); memcpy(b, pb, 8); }

u8 BANKED(fs_mkdir)(cc *p) {
  u8 n;
  if (setp(p, pb)) return 1;
  n = strlen(pb); if (n > 1 && pb[n - 1] == BS) pb[n - 1] = 0;
  if (parse(0)) return 1;
  if (!(pflags & 0x18) || pflags & 0x40) { fs_err = 0xAB; return 1; }
  fr.bc = (u16)mf; fr.de = (u16)kf; fr.hl = (u16)pb;
  if (er(fish(7))) return 1;
  flush(); return 0;
}
u8 BANKED(fs_rename)(cc *from, cc *name) {
  if (setp(name, pb) || parse(0)) return 1;
  if (!(pflags & 0x18) || pflags & 0x42) { fs_err = 0xA6; return 1; }
  memcpy(mg, kf, 48);
  if (look1(from) || busy()) return 1;
  mg[7] = kf[7];
  fr.bc = (u16)mg; fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(9))) return 1;
  flush(); return 0;
}
/* a directory into the root: EXDOS writes nonsense into its ".." entry, so a new one is made there and the contents are moved */
static u8 toroot(cc *from, cc *dir) {
  char *t = xm(strlen(dir) + 14), *p = 0; u8 r = 1; Dir *d;
  strcpy(t, dir); strcat(t, basen(from));
  d = xm(sizeof(Dir));
  if (!fs_mkdir(t)) {
    Ent e;
    for (;;) {
      if (fs_opendir(d, from)) goto out;
      if (!fs_readdir(d, &e)) break;
      p = xm(strlen(from) + 15); strcpy(p, from); strcat(p, "/"); strcat(p, e.name);
      if (fs_move(p, t)) goto out;
      xf(p); p = 0;
    }
    r = fs_unlink(from);
  }
out:
  xf(p); xf(d); xf(t);
  return r;
}
u8 BANKED(fs_move)(cc *from, cc *dir) {
  if (look1(from)) return 1;
  if (mf[0x13] & A_DIR) {
    char *t = fs_abs(*dir ? dir : "."); u8 r = strlen(t) == 3 ? toroot(from, t) : 2;
    xf(t); if (r < 2) return r;
  }
  if (look1(from) || busy() || setp(*dir ? dir : ".", pc)) return 1;
  fr.bc = (u16)pc; fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(10))) return 1;
  flush(); return 0;
}
u8 BANKED(fs_setattr)(cc *p, u8 at, u16 t, u16 d) {
  if (p && look1(p)) return 1;          /* 0: the file that was closed in the call just before, its entry is still in mf and kf */
  mf[0x13] = at; *(u16 *)(mf + 0x1E) = t; *(u16 *)(mf + 0x20) = d;
  fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(11))) return 1;
  flush(); return 0;
}
u8 BANKED(fs_chdir)(cc *p) {
  u8 d, n;
  if (setp(p, pb)) return 1;
  n = strlen(pb); if (n > 1 && pb[n - 1] == BS && pb[n - 2] != ':') pb[n - 1] = 0;
  if (parse(1)) return 1;
  d = kf[7];
  if (pflags & 1) { fr.hl = (u16)pb; if (er(fish(2))) return 1; }
  else { all(); if (find() && fs_err != 0xCF) return 1; }
  hal_exosvar(1, 71, d);
  return 0;
}
/* the one spelling of a path, on the heap: a:/dir/file.txt (names cut to 8.3 as EXDOS does) */
char *BANKED(fs_abs)(cc *p) {
  char *w = xm(80), *r, *o; Sb b; u8 n, dot_;
  sb_init(&b); w[0] = 0;
  if (*p && p[1] == ':') { sb_c(&b, lo((u8)*p)); sb_c(&b, ':'); if (p[2] != '/' && p[2] != BS) cwd_(lo((u8)*p) - 'a' + 1, w); p += 2; }
  else { fs_getcwd(w); if (*p == '/' || *p == BS) w[2] = 0; sb_sn(&b, w, 2); }
  if (w[0] && w[2]) { sb_s(&b, w + 2); sb_c(&b, '/'); }
  sb_s(&b, p); xf(w);
  r = sb_done(&b); w = xm(strlen(r) + 3);
  w[0] = r[0]; w[1] = ':'; o = w + 2; p = r + 2;
  for (;;) {
    while (*p == '/' || *p == BS) p++;
    if (!*p) break;
    if (*p == '.' && (!p[1] || p[1] == '/' || p[1] == BS)) { p++; continue; }
    if (*p == '.' && p[1] == '.' && (!p[2] || p[2] == '/' || p[2] == BS)) { p += 2; while (o > w + 2 && *--o != '/') ; continue; }
    *o++ = '/';
    for (n = dot_ = 0; *p && *p != '/' && *p != BS; p++) {
      if (*p == '.') { if (p[1] && p[1] != '/' && p[1] != BS) *o++ = '.'; dot_ = 1; n = 0; }
      else if (n++ < (dot_ ? 3 : 8)) *o++ = lo((u8)*p);
    }
  }
  if (o == w + 2) *o++ = '/';
  *o = 0; xf(r);
  return w;
}
/* removes the . and .. parts of a path */
void BANKED(norm)(char *d) {
  char *t = xm(210), *o, *p, *e; u8 up_ = 0, drv = 0, abs;
  p = d;
  if (d[1] == ':') { drv = up((u8)d[0]) - 'A' + 1; p += 2; }
  abs = *p == BS;
  for (e = p; *e; e++) if (*e == '.' && e[1] == '.' && (e == p || e[-1] == BS) && (!e[2] || e[2] == BS)) up_ = 1;
  strcpy(t, p); p = t;                  /* (the source; the result grows in d) */
  o = d; if (drv) o += 2;
  if (up_ && !abs) {
    char *w = xm(80);
    cwd_(drv ? drv : FV(71), w);
    if (strlen(w) + strlen(t) < 126) { strcpy(o, w + 2); for (e = o; *e; e++) if (*e == '/') *e = BS; if (e[-1] == BS) e--; *e = 0; abs = 1; } else { e = o; *e = 0; }
    xf(w);
  } else { e = o; *e = 0; }
  while (*p) {
    while (*p == BS) p++;
    if (!*p) break;
    if (*p == '.' && (!p[1] || p[1] == BS)) { p++; continue; }
    if (*p == '.' && p[1] == '.' && (!p[2] || p[2] == BS)) { p += 2; while (e > o && *--e != BS) ; *e = 0; continue; }
    if (abs || e > o) *e++ = BS;
    while (*p && *p != BS) *e++ = *p++;
    *e = 0;
  }
  if (abs && e == o) { *e++ = BS; *e = 0; }
  xf(t);
}
u8 BANKED(fs_df)(u8 d, u32 *t, u32 *f) {
  u16 sc;
  fr.bc = (u16)d << 8;
  if (er(fish(21))) return 1;
  sc = fr.bc >> 8;
  *t = (u32)fr.de * sc * 512; *f = (u32)fr.hl * sc * 512;
  return 0;
}
void BANKED(fs_errstr)(u8 c, char *b) {
  if (c == FE_OPEN) { strcpy(b, "The file is open"); return; }
  fr.a = c; fr.de = (u16)pc; exos(28);
  memcpy(b, pc + 1, 64); b[(u8)pc[0] & 63] = 0;
  if (!b[0]) { strcpy(b, "error "); ltoa10(c, b + 6); }
}


static u8 bcd(u8 v) { return (v >> 4) * 10 + (v & 15); }
static u8 tobcd(u8 v) { return v / 10 << 4 | v % 10; }
void BANKED(hal_time)(u8 *t) {
  exos(32); t[2] = bcd((u8)fr.bc); t[1] = bcd(fr.de >> 8); t[0] = bcd((u8)fr.de);
  exos(34); t[5] = bcd((u8)fr.bc); t[4] = bcd(fr.de >> 8); t[3] = bcd((u8)fr.de);
}
u8 BANKED(hal_settime)(u8 *t) {
  u32 n = now(), k; if (n < t0) n += 86400; k = n - t0;         /* (the time since the start goes on) */
  fr.bc = tobcd(t[2]); fr.de = (u16)tobcd(t[1]) << 8 | tobcd(t[0]);
  if (exos(31)) return 1;
  n = now(); if (n < k) n += 86400; t0 = n - k;
  fr.bc = tobcd(t[5]); fr.de = (u16)tobcd(t[4]) << 8 | tobcd(t[3]);
  return exos(33);
}
u32 BANKED(now)(void) { exos(32); return (u32)bcd((u8)fr.bc) * 3600 + bcd(fr.de >> 8) * 60 + bcd((u8)fr.de); }
u16 BANKED(hal_ticks)(void) { u32 n = now(); if (n < t0) n += 86400; return (u16)(n - t0); }
/* the shapes of the characters that mc redraws are read from the fresh screen */
char glyphs[8][9];
static void capture(void) {
  u16 a; u8 i, j;
  con_write("|\177{}`\\[]", 8);
  fr.a = 41; fr.bc = 0x0300; exos(11); a = fr.bc;
  for (i = 0; i < 9; i++) {
    far_rd(0xFC + (a >> 14), a & 0x3FFF, pc, 8); a += 80;
    for (j = 0; j < 8; j++) glyphs[j][i] = pc[j] & 0x7E;
  }
  con_write("\r\031", 2);              /* (clearing the whole screen would take 0.4 s) */
}
/* the first variables and aliases */
static void dflt(cc *n, cc *v) { var_set(n, v); }
u8 ret_init(void); extern char *sdir, *selfp;
/* the directory of BASH.COM: bash.rc and all of our files are there, whatever the current drive is. BASH.COM alone in \\BIN: they are in the root */
static void where(cc *cwd) {
  char *t, *q; Ent *e;
  if (*selfp == 'B') { sdir = kdup(cwd); return; }
  sdir = kdup("f:/bin"); t = strchr(selfp, BS);
  *sdir = selfp[1] == ':' ? lo((u8)*selfp) : *cwd;
  if (t[1] == 'B' && t[4] == BS) { q = joinpath(sdir, "bash.man"); e = xm(sizeof(Ent)); if (fs_stat(q, e)) t = 0; xf(e); xf(q); } else t = 0;
  if (!t) sdir[3] = 0;
}
/* alias_set is in another bank, which cannot see the literals of this one */
static void al(cc *name, cc *text) { char *n = kdup(name), *t = kdup(text); alias_set(n, t); xf(n); xf(t); }
void BANKED(init_env)(void) {
  char *cwd = xm(80);
  t0 = now(); capture(); scr_sync(0);
  fs_getcwd(cwd);
  where(cwd); dflt("HOME", sdir); dflt("PWD", cwd);
  { char p[10]; strcpy(p, ".;?:/bin"); p[2] = sdir[0]; dflt("PATH", p); }        /* the drive of the shell */
  xf(cwd);
  var_find("HOME")->fl |= VF_X; var_find("PWD")->fl |= VF_X; var_find("PATH")->fl |= VF_X;
  dflt("PS1", "\\[\\e[32m\\]\\w\\[\\e[0m\\]\\$ "); dflt("PS2", "> "); dflt("PS4", "+ ");
  dflt("IFS", " \t\n");
  dflt("HOSTTYPE", "z80"); dflt("HOSTNAME", "ep128"); dflt("SHELL", "bash");
  dflt("COLUMNS", "80"); dflt("LINES", "24"); { u8 m[8]; hal_meminfo(m); dflt("EDITOR", m[5] < 12 ? "edit" : "epvi"); dflt("SAVER", m[5] < 12 ? "0" : "5"); } dflt("HISTFILE", "bash.his");
  al("ll", "ls -l"); al("la", "ls -a"); al("vi", "epvi"); al("dir", "ls -l");
  if (!ret_init()) { outs("\033[36m"); outs(version); outs("\033[0m   help = commands, mc = file manager\n"); }
}
#endif
