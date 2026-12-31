/* Coming back from a program: the resident part (ret.s) is loaded from the end of BASH.COM when the first
   program starts. It answers to "BASIC" while it is armed. What the shell has to know again is written
   to its store: the variables (snap_put in start.c) and shell commands. */
#include "sh.h"
#include "hal.h"      /* this is in bank 8 (see install) */
#ifndef HOST
void snap_put(Sb *b, u16 max); cc *snap_get(cc *p); void crlf(cc *p); void direct(cc *path);
#define STORE 6144u                     /* also in tools/link.py */
#define FEED 100                        /* also in ret.s; the head of the store: armed, back, inb, fch, feed */
#define HEAD (4 + FEED)
#define CR 43
extern struct { u32 off; u16 size; } banktab[NBK]; extern u8 bankseg[NBK];
char *sdir;                      /* where our files are, beside BASH.COM (where() in hal2.c) */
extern char *selfp;
u8 ret_st;                              /* not 0: a return, bash.rc is running */
u8 noret;                               /* exec: don't come back */
u8 ret_sm;                              /* asm -r: a small program */
static char *aft;                       /* what comes after the program that starts now, instead of the old mc (see ret_back) */
static u8 query(u16 *a) {               /* the segment and the address of the store, 0 = not loaded */
  strcpy(pb, "\005BASHR"); fr.bc = 0; fr.de = (u16)pb;
  if (exos(26) || (u8)fr.bc) return 0;
  *a = fr.de & 0x3FFF; return fr.bc >> 8;
}
static u8 install(char *path, u16 *a) {
  u8 r; char *p;
  fr.de = (u16)pb; exos(20);
  if ((u8)pb[1] < 3) for (r = 1; r < NBK; r++) if (r != 8 && bankseg[r]) { seg_put(bankseg[r]); bankseg[r] = 0; }   /* room for it; they are loaded again */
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
  u8 i, k = selfp[2 + (selfp[1] == ':')] == 'I' ? 2 : 0; char *p; Sb b;     /* (first the place where it was at the start: \\BIN) */ Ent *e = xm(sizeof(Ent));
  for (i = 0; i < 4; i++, k = i - 1) {
    sb_init(&b);
    if (!k) sb_s(&b, sdir); else sb_sn(&b, sdir, 2);
    if (b.p[b.n - 1] != '/') sb_c(&b, '/');
    if (k == 2) sb_s(&b, "bin/");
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
/* "load": a floppy, its motor needs the interrupts; "LOAD": ret.s stops them, or the EXOS sometimes hangs while it loads (its stack and the one of the interrupt meet) */
#define LOADC ((*p | 32) < 'e' ? "load " : "LOAD ")
/* before a program starts: bas = the BASIC (back with :bash), keys = what it gets as typed.
   1 = it must not start (bash.rc after a return), 2 = the keys can't be given */
static u8 ret_arm(u8 bas, cc *keys, cc *vp, u8 sim, u8 cm) {       /* vp: the path of EPVI; cm: one of our three programs, they surely come back (2: EPZ80 without a file; at 128 KB its lessons do not fit beside the resident part); sim: a small program, it leaves enough memory */
  u16 a, n; u8 seg; char *p, *t, *q; Sb b; cc *v;
  if (ret_st) return 1;
  t = sdup("BASHRET"); v = var_get(t); xf(t);
  seg = query(&a);
  if (seg) { memset(pc, 0, 5); far_wr(seg, a, pc, 5); }
  fr.de = (u16)pb; exos(20);
  if (cm == 2 && (u8)pb[5] < 12) { if (seg) { errs("epz80", 0, "the lessons do not fit any more: RESET twice, then epz80 first"); return 3; } return 0; }
  if (!keys && (noret || (v && *v == '0'))) return 0;
  if (!seg && !keys && !sim && !(v && *v == '1') && (u8)pb[5] < 12) return 0;    /* 128 KB: the program may need all of it */
  if (!(p = home())) return 2;
  if (!seg) seg = install(p, &a);
  if (!seg) { xf(p); return 2; }
  sb_init(&b); n = strlen(p) - 9;
  lstr(&b, "CD ", p, n > 2 ? n : 3); lstr(&b, "", p, 2); lstr(&b, LOADC, p + n + 1, 8); sb_c(&b, 0);
  n = b.n; sb_c(&b, 0); sb_c(&b, 0);    /* here comes the length of the rest */
  snap_put(&b, STORE - HEAD - 500);
  if ((q = mc_state()) != 0) { sb_s(&b, q); xf(q); }
  if (aft && !mc_on) sb_s(&b, aft);     /* (mc is the last line: what follows it in the old text is only #e and an empty line) */
  if (vp) { q = fs_abs(vp); sb_s(&b, "\n#e "); sb_s(&b, q); xf(q); }
  if (cm && !noret && !(v && *v == '0')) hist_tail(&b, STORE - HEAD - 8);
  sb_c(&b, 0);
  *(u16 *)(b.p + n) = b.n - n - 2;
  far_wr(seg, a + HEAD, b.p, b.n);
  memset(pc, 0, HEAD); pc[0] = !bas && !noret && !(v && *v == '0'); pc[2] = bas; pc[3] = bas ? 0 : 2;   /* (EPVI has the keyboard on channel 2) */
  strcpy(pc + 4, keys ? keys : ""); far_wr(seg, a, pc, HEAD);
  xf(sb_done(&b)); xf(p);
  return 0;
}
/* A program from an SD card: no interrupt may come while the EXOS loads it, or the machine hangs now and then. The resident part lets
   them come again when the program begins (stub in ret.s), so without it, or with an older one, everything stays as it was. Only for
   the type that starts at 100h (5; 7: an extension comes before it in the file); a floppy needs the interrupts for its motor */
static void quiet(cc *path) {
  u16 a; u8 seg; char *p = fs_abs(path); Str *s; i16 c = 1;
  if (!(seg = query(&a))) direct(p);    /* (comes back if it cannot load it) */
  else if ((*p | 32) >= 'e') {
    far_rd(seg, a - 2, pc, 1);
    if ((u8)pc[0] == 0xA5) {
      s = str_open(p, 0);
      if (s) { c = sgetc(s); if (!c) c = (sgetc(s) | 2) != 7; str_close(s); }
      if (!c) { fs_sync(0); pc[0] = 1; far_wr(seg, a - 1, pc, 1); fr.bc = 0x100; fr.de = 0; exos(16); }
    }
  }
  xf(p);
}
/* a program of the machine: .com, or a BASIC program (0: only the BASIC) */
struct Me *me;                         /* mcedit is open (mced.h) */
i16 BANKED(run_prog)(cc *path, char **v, u16 n, u8 bas) {
  Sb k, l; char *t; cc *p; u8 r, vi = 0, sim = 0, cm = 0, ep = 0;
  if (!bas && n && progver(path, v, n)) return status;
  if (me) { errs(path ? path : "basic", 0, "no program can run while mcedit is open"); return 126; }      /* (the text would be lost) */
  if (bas && path) crlf(path);
  sb_init(&k);
  if (bas) {
    if (!path || strlen(path) < FEED - 50) sb_s(&k, aft && *aft == '#' ? "PRINT \":epvi = EPVI, :bash = shell\"\r" : "PRINT \":bash = back to the shell\"\r");
    if (path) { sb_s(&k, "RUN \""); for (p = path; *p; p++) sb_c(&k, *p == '/' ? BS : *p); sb_s(&k, "\"\r"); }
  } else {
    cm = extis(path, "epvi.com") || extis(path, "epz80.com") || extis(path, "epba.com"); ep = extis(path, "epsuite.com");
    ep |= extis(path, "epdiag.com"); vi = n && (cm || ep);     /* the ones that can take a name */
    if (vi) { sb_s(&k, ":e "); for (p = v[0]; *p; p++) sb_c(&k, *p == '/' ? BS : *p); sb_c(&k, '\r'); if (n > 1 && v[1][0] == 27) sb_s(&k, v[1] + 1); }
  }
  sim = ret_sm || ep || (!bas && extis(path, "epinfo.com")); ret_sm = 0;     /* (EPDIAG, before 1.1.1 EPINFO, leaves one segment free at 128 KB: enough for the way back) */
  t = sb_done(&k);
  if (strlen(t) >= FEED) { errs("bash", path, "the name is too long"); xf(t); return status = 126; }
  if (!n && !bas && extis(path, "epz80.com")) cm = 2;
  r = ret_arm(bas, *t ? t : 0, extis(path ? path : "", "epvi.com") ? path : 0, sim, cm); xf(t);
  if (r == 1) return 0;
  if (r == 3) return status = 126;
  if (r == 2 && (path && (bas || vi))) { errs("bash", 0, "not enough memory, or no BASH.COM on the disk"); return status = 126; }
  hist_save(); con_flush();
  sb_init(&l); if (bas) sb_s(&l, "BASIC"); else { sb_s(&l, "LOAD "); for (p = path; *p; p++) sb_c(&l, *p == '/' ? BS : *p); }
  t = sb_done(&l);
  if (!bas) quiet(path);
  if (hal_ext(t)) errs(bas ? "basic" : t + 5, 0, "cannot load");
  xf(t);
  return status = 126;
}
/* at the start: 1 = a program has just ended */
u8 ret_init(void) {
  u16 a; u8 seg;
  if (noret || !(seg = query(&a))) return 0;       /* (noret: :eptest, see once) */
  far_rd(seg, a, pc, 2); ret_st = pc[1];
  memset(pc, 0, 5); far_wr(seg, a, pc, 5);
  if (ret_st == 1) outln("bash: the program could not be loaded (too big?)");
  return ret_st;
}
/* What EPVI or EPZ80 wants, in t: "RUNB", the path, 0, keys, 0 = run this BASIC program or assembler source ("RUNC", or BASRUN=basc in bash.rc: compile the BASIC program and run that); "DBUG" = the same source in
   EPZ80, a .bas in EPBA (all three may ask: EPVI, EPBA for the machine code of a program, EPZ80 to go back from it); "EDIT" = this file in EPVI; "RUNA" = RUNC, but EPBA asks and EPBA comes back. m = the lines which are waiting; new lines come before them */
static char *want(char *t, char *m) {
  char *q, *vi = 0, *k = t + strlen(t) + 1, *f = t + 4; Sb b; u8 a;
  a = !memcmp(t, "RUNB", 4) ? 1 : !memcmp(t, "RUNC", 4) ? 4 : !memcmp(t, "RUNA", 4) ? 5 : !memcmp(t, "DBUG", 4) ? 2 : !memcmp(t, "EDIT", 4) ? 3 : 0;
  if (!a) return m;
  q = t; while ((q = strchr(q, BS)) != 0) *q = '/';
  if (a == 1 && (extis(f, ".asm") || extis(f, ".z80") || extis(f, ".s") || extis(f, ".inc"))) a = 0;
  if (a == 1 && *(q = vgets("BASRUN"))) a = eq(q, "basc") ? 4 : 1;
  q = m;
  if (a == 5) vi = "epba";              /* EPBA comes back, and after it whatever was waiting */
  else if (!memcmp(m, "asm -E '", 8)) {      /* this line would start EPVI, too */
    vi = m + 8; q = strchr(vi, '\''); if (q) *q++ = 0;
    if (q && (q = strchr(q, '\n')) != 0) q++; else q = vi + strlen(vi);
  } else {
    for (q = m; *q && !(q[0] == '#' && q[1] == 'e'); q++) ;
    if (*q) { vi = q + 3; *q = 0; if ((q = strchr(vi, '\n')) != 0) *q = 0; }
    q = m;
  }
  sb_init(&b);
  if (a == 1) { sb_s(&b, "basic '"); sb_s(&b, f); sb_s(&b, "'\n#v '"); }
  else if (!a || a >= 4) { sb_s(&b, a ? "basc -er '" : "asm -epr '"); sb_s(&b, f); sb_s(&b, "'\nasm -E '"); }
  else if (a == 2) {
    cc *d = extis(f, ".bas") ? "epba" : "epz80";
    sb_s(&b, d); sb_s(&b, " '"); sb_s(&b, f); sb_s(&b, "' '\033"); sb_s(&b, k); sb_c(&b, '\'');
    if (!vi) { sb_c(&b, '\n'); goto end; }          /* started from the prompt: no editor waits for the end of it */
    sb_s(&b, " || ASMERR='"); sb_s(&b, f); sb_s(&b, "\t0\t"); sb_s(&b, d); sb_s(&b, ".com is not found'\nasm -E '");
  }
  else sb_c(&b, '\'');
  sb_s(&b, vi ? vi : "epvi"); sb_s(&b, "' '"); sb_s(&b, f); sb_s(&b, "' '\033"); sb_s(&b, k); sb_s(&b, "'\n");
end:
  sb_s(&b, q); xf(m); return sb_done(&b);
}
/* After bash.rc: everything as it was. The last text in the store: a line for each program that has to come back (the last one: mc).
   EPVI can ask for a run of a BASIC program: it writes 0, "RUNB", the path, 0, keys, 0 to the feed of the store before it ends (want()).
   Then the BASIC starts with that program, and :epvi (the line with #v) brings EPVI back with the same file; the keys are typed there */
void BANKED(ret_back)(void) {
  u16 a, b; u8 seg, i, c, back = ret_st; char *t, *m, *q; Sb k;
  if (!ret_st) return;
  ret_st = 0;
  seg = query(&a); b = a + HEAD;
  for (i = 0; i < 3; i++) { far_rd(seg, b, &c, 1); b += c + 1; }
  b++;
  far_rd(seg, b, pc, 2);                /* the length (0 after ret_exit) */
  if (*(u16 *)pc) {
    t = xm(*(u16 *)pc + 1); far_rd(seg, b + 2, t, *(u16 *)pc);
    m = sdup(snap_get(t)); xf(t); epath(0);
  } else m = sdup("");
  if (m && (q = strchr(m, 1)) != 0) {   /* the newest lines of the history (hist_tail) */
    *q++ = 0;
    do { t = strchr(q, 1); if (t) *t++ = 0; hist_add(q); q = t; } while (q);
  }
  heap_pack(1);                          /* (everything was made behind t) */
  t = xm(96); far_rd(seg, a + 5, t, 95); t[95] = 0;
  if (m) m = want(t, m);
  xf(t);
  if (back == 3) {                      /* :epvi */
    q = m && !memcmp(m, "#v ", 3) ? 0 : m; sb_init(&k); sb_s(&k, q ? "epvi\n" : m ? m + 3 : "epvi\n"); if (q) sb_s(&k, q); xf(m); m = sb_done(&k);
  }
  for (t = m; t && *t; t = q) {
    q = strchr(t, '\n'); if (q) *q++ = 0;
    if (*t == '#') continue;
    aft = q && *q ? q : 0; run_string(t); aft = 0;
    if (flow) break;
  }
  xf(m);
}
/* exit: in the BASIC :bash starts the shell again, :epvi the editor */
void BANKED(ret_exit)(void) {
  u16 a, n; u8 seg = query(&a); char *p, *t; cc *v; Sb b;
  if (ret_st) return;
  t = sdup("BASHRET"); v = var_get(t); xf(t);
  fr.de = (u16)pb; exos(20);
  if ((v && *v == '0') || (!seg && !(v && *v == '1') && (u8)pb[5] < 12) || !(p = home())) return;
  if (!seg) seg = install(p, &a);
  if (seg) {
    sb_init(&b); n = strlen(p) - 9;
    lstr(&b, "CD ", p, n > 2 ? n : 3); lstr(&b, "", p, 2); lstr(&b, LOADC, p + n + 1, 8); sb_c(&b, 0); sb_c(&b, 0); sb_c(&b, 0);
    far_wr(seg, a + HEAD, b.p, b.n); memset(pc, 0, HEAD); pc[2] = 2; far_wr(seg, a, pc, HEAD); xf(sb_done(&b));
  }
  xf(p);
}
#endif
