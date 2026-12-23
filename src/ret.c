/* Coming back from a program: the resident part (ret.s) is loaded from the end of BASH.COM when the first
   program starts. It answers to "BASIC" while it is armed. What the shell has to know again is written
   to its store as shell commands. */
#include "sh.h"
#include "hal.h"      /* this is in bank 8 (see install) */
#ifndef HOST
#define STORE 6144u                     /* also in tools/link.py */
#define CR 43
extern struct { u32 off; u16 size; } banktab[NBK]; extern u8 bankseg[NBK];
static char *sdir;                      /* where the shell was started */
u8 ret_st;                              /* not 0: a return, bash.rc is running */
u8 noret;                               /* exec: don't come back */
static u8 query(u16 *a) {               /* the segment and the address of the store, 0 = not loaded */
  strcpy(pb, "\005BASHR"); fr.bc = 0; fr.de = (u16)pb;
  if (exos(26) || (u8)fr.bc) return 0;
  *a = fr.de & 0x3FFF; return fr.bc >> 8;
}
static u8 install(char *path, u16 *a) {
  u8 r; char *p;
  for (r = 1; r < NBK; r++) if (r != 8 && bankseg[r]) { seg_put(bankseg[r]); bankseg[r] = 0; }   /* room for it; they are loaded again */
  strcpy(pb + 1, path); pb[0] = strlen(path);
  for (p = pb + 1; *p; p++) if (*p == '/') *p = BS;
  fr.a = CR; fr.de = (u16)pb;
  if (exos(1)) return 0;
  memset(pc, 0, 16); *(u32 *)pc = banktab[0].off + 8;
  fr.a = CR; fr.bc = 1; fr.de = (u16)pc; r = exos(10);
  if (!r) { fr.a = CR; fr.de = (u16)pc; r = exos(29); }
  fr.a = CR; exos(3);
  return r ? 0 : query(a);
}
static char *home(void) {               /* the path of BASH.COM (heap), 0 = not found */
  u8 i; char *p; Sb b; Ent *e = xm(sizeof(Ent));
  for (i = 0; i < 3; i++) {
    sb_init(&b);
    if (!i) sb_s(&b, sdir); else sb_sn(&b, sdir, 2);
    if (b.p[b.n - 1] != '/') sb_c(&b, '/');
    if (i == 2) sb_s(&b, "bin/");
    sb_s(&b, "bash.com"); p = sb_done(&b);
    if (!fs_stat(p, e)) { xf(e); return p; }
    xf(p);
  }
  xf(e); return 0;
}
static void lstr(Sb *b, cc *a, cc *s, u16 n) {
  sb_c(b, (char)(strlen(a) + n)); sb_s(b, a);
  for (; n; n--, s++) sb_c(b, *s == '/' ? BS : *s);
}
/* before a program starts; 1 = it must not start (bash.rc after a return) */
u8 BANKED(ret_arm)(void) {
  u16 a, n; u8 seg; char *p, *t, *q; Sb b; cc *v;
  if (ret_st) return 1;
  t = sdup("BASHRET"); v = var_get(t); xf(t);
  seg = query(&a);
  if (seg) { pc[0] = pc[1] = 0; far_wr(seg, a, pc, 2); }
  if (noret || (v && *v == '0')) return 0;
  fr.de = (u16)pb; exos(20);
  if (!seg && !(v && *v == '1') && (u8)pb[5] < 12) return 0;   /* 128 KB: the program may need all of it */
  if (!(p = home())) return 0;
  if (!seg) seg = install(p, &a);
  if (!seg) { xf(p); return 0; }
  sb_init(&b); n = strlen(p) - 9;
  lstr(&b, "CD ", p, n > 2 ? n : 3); lstr(&b, "", p, 2); lstr(&b, "LOAD ", p + n + 1, 8); sb_c(&b, 0);
  t = sdup("declare -p; alias"); q = cmdsub(t); xf(t);
  if (b.n + strlen(q) < STORE - 500) { sb_s(&b, q); sb_c(&b, '\n'); }
  xf(q);
  q = xm(80); fs_getcwd(q); sb_s(&b, "cd '"); sb_s(&b, q); sb_s(&b, "'\n"); xf(q);
  sb_c(&b, 0);                          /* (apart: the big text is freed before mc starts) */
  if ((q = mc_state()) != 0) { sb_s(&b, q); xf(q); }
  sb_c(&b, 0);
  far_wr(seg, a + 2, b.p, b.n);
  pc[0] = 1; far_wr(seg, a, pc, 1);
  xf(sb_done(&b)); xf(p);
  return 0;
}
/* at the start: 1 = a program has just ended */
u8 ret_init(cc *cwd) {
  u16 a; u8 seg = query(&a);
  sdir = kdup(cwd);
  if (!seg) return 0;
  far_rd(seg, a, pc, 2); ret_st = pc[1];
  pc[0] = pc[1] = 0; far_wr(seg, a, pc, 2);
  if (ret_st == 1) outln("bash: the program could not be loaded (too big?)");
  return ret_st;
}
void BANKED(ret_back)(void) {           /* after bash.rc: everything as it was */
  u16 a; u8 seg, i, c; char *t;
  if (!ret_st) return;
  ret_st = 0;
  seg = query(&a); a += 2;
  for (i = 0; i < 3; i++) { far_rd(seg, a, &c, 1); a += c + 1; }
  a++;
  t = xm(STORE); far_rd(seg, a, t, STORE - 200); t[STORE - 200] = 0;
  { char *m = t + strlen(t) + 1;
    m = m < t + STORE - 200 ? sdup(m) : 0;
    run_string(t); xf(t);
    if (m) { run_string(m); xf(m); } }
}
#endif
