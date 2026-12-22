/* the rarely used half of the hal (a code bank) */
#include "sh.h"
#include "hal.h"
#ifndef HOST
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
  if (look1(from)) return 1;
  mg[7] = kf[7];
  fr.bc = (u16)mg; fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(9))) return 1;
  flush(); return 0;
}
u8 BANKED(fs_move)(cc *from, cc *dir) {
  if (look1(from) || setp(*dir ? dir : ".", pc)) return 1;
  fr.bc = (u16)pc; fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(10))) return 1;
  flush(); return 0;
}
u8 BANKED(fs_setattr)(cc *p, u8 at, u16 t, u16 d) {
  if (look1(p)) return 1;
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
void BANKED(fs_getcwd)(char *b) {
  char *q;
  u8 d = FV(71);
  b[0] = 'a' - 1 + d; b[1] = ':'; b[2] = '/'; b[3] = 0;
  fr.bc = (u16)d << 8; if (fish(3)) return;
  far_rd(0xFF, fr.hl & 0x3FFF, b + 3, 66);
  b[69] = 0;
  for (q = b + 3; *q; q++) if (*q == BS) *q = '/'; else *q = lo(*q);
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
  fr.bc = tobcd(t[2]); fr.de = (u16)tobcd(t[1]) << 8 | tobcd(t[0]);
  if (exos(31)) return 1;
  fr.bc = tobcd(t[5]); fr.de = (u16)tobcd(t[4]) << 8 | tobcd(t[3]);
  return exos(33);
}
u32 BANKED(now)(void) { exos(32); return (u32)bcd((u8)fr.bc) * 3600 + bcd(fr.de >> 8) * 60 + bcd((u8)fr.de); }
u16 BANKED(hal_ticks)(void) { u32 n = now(); if (n < t0) n += 86400; return (u16)(n - t0); }
/* the first variables and aliases */
static void dflt(cc *n, cc *v) { var_set(n, v); }
void BANKED(init_env)(void) {
  char *cwd = xm(80);
  t0 = now();
  fs_getcwd(cwd);
  dflt("HOME", cwd); dflt("PWD", cwd); dflt("PATH", ".;/bin"); xf(cwd);
  var_find("HOME")->fl |= VF_X; var_find("PWD")->fl |= VF_X; var_find("PATH")->fl |= VF_X;
  dflt("PS1", "\\[\\e[32m\\]\\w\\[\\e[0m\\]\\$ "); dflt("PS2", "> "); dflt("PS4", "+ ");
  dflt("IFS", " \t\n");
  dflt("HOSTTYPE", "z80"); dflt("HOSTNAME", "ep128"); dflt("SHELL", "bash");
  dflt("COLUMNS", "80"); dflt("LINES", "24"); dflt("EDITOR", "epvi"); dflt("HISTFILE", "bash.his");
  alias_set("ll", "ls -l"); alias_set("la", "ls -a"); alias_set("vi", "epvi"); alias_set("dir", "ls -l");
  outs("\033[36m"); outs(version); outs("\033[0m   help = commands, mc = file manager\n");
}
#endif
