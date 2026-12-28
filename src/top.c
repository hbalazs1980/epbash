/* top: what is in the memory, and what the processor does. The machine runs one program at a time, so the "processes" are the parts of the
   shell: the core, the code banks that were needed so far, the resident part (ret.s), the segments of the pipes and lists.
   The variables are in this bank (--dataseg in tools/link.py): banklk keeps it in the memory while top runs */
#include "sh.h"
#ifdef HOST
#define NBK 51
static u8 banklk, bankseg[NBK] = { 0, 1, 1 }, bankuse[NBK] = { 0, 1 }, curbank = 48; static struct { u32 off; u16 size; } banktab[NBK];
#else
#include "hal.h"
extern u8 banklk, bankuse[NBK], curbank; extern struct { u32 off; u16 size; } banktab[NBK]; extern Fh *fh[12]; 
#include "spin.h"
#endif
#define ME 47
#define B(f) i16 BANKED(f)(i16 n, char **v)
#define NR 70
typedef struct { u8 pid, seg, st; u16 kb; } Row;         /* pid: the bank; 0 the core, 200 ... the others (what()); kb: tenths */
static Row r[NR]; static u8 nr, first, bysize, bat;
static u8 bk[160], nb;                  /* the bank of every built-in command */
static u16 full, idl, bsy;              /* turns of the loop in a frame; how much was left, how long the picture took (0.1 %) */
static u8 mi[8], exv; static u16 sum[24]; static Sb b; static u8 ch[6], nch;
/* the parts without a command of their own, or with more than that */
static cc *lab(u8 p) {
  switch (p) {
  case 0: return "[shell] core, variables, heap";
  case 200: return "[exos] system, screen";
  case 201: return "[return] brings the shell back after a program";
  case 202: return "[data] pipes, lists, histories";
  case 203: return "[free]";
  case 1: return "[parser] arithmetic, assignments";
  case 2: return "[expansion] $x *.txt, table of the commands";
  case 9: return "mc: panels"; case 10: return "[screen] line editor"; case 12: return "awk: functions"; case 13: return "[TAB] mc: menus"; case 14: return "[viewer]";
  case 23: return "bc: numbers"; case 25: return "mc: copy, move"; case 26: case 27: return "play: formats"; case 29: return "check: FAT, mc: info"; case 30: return "[start]";
  case 32: return "asm: translator"; case 37: return "paint: files"; case 40: return "mc: windows"; case 41: case 42: case 44: case 45: return "mcedit: parts";
   case 50: return "sheet: files"; case 46: return "mcview: text";
  }
  return "";
}
#ifndef HOST
#endif
static void add(u8 pid, u8 seg, u8 st, u16 kb) { Row *q = r + nr; if (nr == NR) return; q->pid = pid; q->seg = seg; q->st = st; q->kb = kb; nr++; }
static void sbf(Sb *s, u16 v) { sb_n(s, v / 10); sb_c(s, '.'); sb_c(s, '0' + v % 10); }
static void num(u16 v, u8 w, u8 f) {    /* right aligned; f: tenths */
  u16 k; Sb s;
  sb_init(&s); if (f) sbf(&s, v); else sb_n(&s, v); sb_c(&s, 0);
  for (k = s.n - 1; k < w; k++) sb_c(&b, ' ');
  sb_s(&b, s.p); xf(s.p);
}
static void put(u8 y) {                 /* the line b goes to the screen if it is not there yet */
  u16 h = 5381, i; char *p;
  sb_c(&b, 0); p = b.p;
  if (bat) { outln(p); b.n = 0; return; }
  for (i = 0; p[i]; i++) h = (h << 5) + h ^ (u8)p[i];
  if (!h) h = 1;
  if (h != sum[y]) { sum[y] = h; outs("\033["); outn(y + 1); outs(";1H\033[0m"); outs(p); outs("\033[0m\033[K"); }
  b.n = 0;
}
static void col(cc *s) { if (!bat) sb_s(&b, s); }
static void bar(u16 v, u16 of) {        /* 20 places */
  u8 k = of ? (u8)((u32)v * 20 / of) : 0, i;
  sb_s(&b, "  ["); for (i = 0; i < 20; i++) sb_c(&b, i < k ? '|' : ' '); sb_c(&b, ']');
}
static void look(void) {                /* the list */
  u8 i, k, n = 0; u16 sys;
  { u8 m[8]; hal_meminfo(m); memcpy(mi, m, 8); } nr = 0;
#ifndef HOST
  add(0, dseg, 'S', 480);
  n = mi[2] - 3; for (i = 1; i < NBK; i++) if (bankseg[i]) n--;         /* what the shell has besides of its code */
  strcpy(pb, "\005BASHR"); fr.bc = 0; fr.de = (u16)pb; i = exos(26) || (u8)fr.bc ? 0 : fr.bc >> 8;
  sys = (u16)(u8)(mi[5] - mi[1] - mi[2]) * 160;
  if (i && sys >= 160) { sys -= 160; add(201, i, 'S', 160); }
#else
  sys = 32;
#endif
  add(200, 0xFF, 'S', sys);
  for (k = 1; k < NBK; k++) if (bankseg[k]) add(k, bankseg[k], k == curbank ? 'R' : bankuse[k] ? 'S' : 'I', (u16)((u32)banktab[k].size * 10 >> 10));
  if (n) add(202, 0, 'S', (u16)n * 160);
  add(203, 0, ' ', (u16)mi[1] * 160);
  if (bysize) for (i = 1; i < nr; i++) { Row t = r[i]; for (k = i; k && r[k - 1].kb < t.kb; k--) r[k] = r[k - 1]; r[k] = t; }
}
static void cmds(u8 p) {                /* what is in a bank: a name, then the commands */
  cc *l = lab(p); u8 i; u16 n0 = b.n; char t[12];
  sb_s(&b, l);
  if (p < NBK && p != 2) for (i = 0; i < nb; i++) if (bk[i] == p) {
    bi_name(i, t);
    if (b.n - n0 + strlen(t) > 45) { sb_s(&b, " +"); break; }
    if (b.n != n0) sb_c(&b, ' '); sb_s(&b, t);
  }
}
static cc hx[] = "0123456789ABCDEF";
static void two(u8 v) { sb_c(&b, '0' + v / 10); sb_c(&b, '0' + v % 10); }
static void show(void) {
  u8 i, y, n = 0, k; u8 t[6]; u16 u = hal_ticks(), x, tot = (u16)mi[5] << 4, fre = (u16)mi[1] << 4;
  hal_time(t);
  sb_s(&b, "top - "); two(t[2]); sb_c(&b, ':'); two(t[1]); sb_c(&b, ':'); two(t[0]);
  sb_s(&b, " up "); sb_n(&b, u / 3600); sb_c(&b, ':'); two(u / 60 % 60); sb_c(&b, ':'); two(u % 60);
  sb_s(&b, ",  EXOS "); sb_c(&b, '0' + (exv >> 4)); sb_c(&b, '.'); sb_c(&b, '0' + (exv & 15));
  sb_s(&b, ",  Z80 "); sbf(&b, (u16)((u32)full * 51 / 2000)); sb_s(&b, " MHz");
  put(0);
  for (i = 1; i < NBK; i++) if (bankseg[i]) n++;
  sb_s(&b, "Tasks: "); sb_n(&b, n); sb_s(&b, " of "); sb_n(&b, NBK - 1); sb_s(&b, " parts of the shell loaded,  "); k = 0;
#ifndef HOST
  for (i = 0; i < 12; i++) if (fh[i]) k++;
#endif
  sb_n(&b, k); sb_s(&b, " files open,  channels"); for (i = 0; i < nch; i++) { sb_c(&b, ' '); sb_n(&b, ch[i]); }
  put(1);
  x = idl > 1000 ? 1000 : idl;          /* what the interrupts leave */
  { u16 us = (u16)((u32)bsy * x / 1000);
    sb_s(&b, "%Cpu:  "); num(us, 5, 1); sb_s(&b, " top, "); num(1000 - x, 5, 1); sb_s(&b, " interrupts, "); num(x - us, 5, 1); sb_s(&b, " idle "); bar(1000 - x + us, 1000); }
  put(2);
  sb_s(&b, "KB Mem: "); num(tot, 5, 0); sb_s(&b, " total, "); num(fre, 5, 0); sb_s(&b, " free, "); num(tot - fre, 5, 0); sb_s(&b, " used       "); bar(tot - fre, tot);
  put(3);
  x = HEAP1 - HEAP0; u = heap_free();
  sb_s(&b, "Heap:   "); num(x, 5, 0); sb_s(&b, " bytes, "); num(u, 5, 0); sb_s(&b, " free, "); num(heap_big(), 5, 0); sb_s(&b, " in one piece"); bar(x - u, x);
  put(4);
  put(5);
  col("\033[33m"); sb_s(&b, " PID  SEG  S     KB  %MEM  COMMAND"); put(6);
  k = bat ? NR : 23 - 7; if (first + k > nr) first = nr > k ? nr - k : 0;
  for (y = 0; y < k; y++) {
    Row *q = r + first + y;
    if (first + y < nr) {
      if (q->st == 'R') col("\033[33m"); else if (q->pid > 199) col("\033[36m");
      if (q->pid < 200) num(q->pid, 4, 0); else sb_s(&b, "   -");
      sb_s(&b, "  "); if (q->seg) { sb_c(&b, hx[q->seg >> 4]); sb_c(&b, hx[q->seg & 15]); } else sb_s(&b, " -");
      sb_s(&b, "   "); sb_c(&b, q->st); sb_c(&b, ' '); num(q->kb, 6, 1); num(tot ? (u16)((u32)q->kb * 100 / tot) : 0, 6, 1); sb_s(&b, "  ");
      cmds(q->pid);
    } else if (bat) break;
    put(7 + y);
  }
  if (!bat) { col("\033[36m"); sb_s(&b, "q quit   k kill   s sort by "); sb_s(&b, bysize ? "number" : "size  "); sb_s(&b, "   d delay   up, down   SPACE now"); put(23); }
}
static i16 asknum(cc *q) {              /* a number in the last line; -1 = none */
  i16 c, v = -1;
  outs("\033[24;1H\033[31m"); outs(q); outs("\033[K"); sum[23] = 0;
  for (;;) {
    con_flush(); c = con_key();
    if (isdg(c) && v < 100) { v = (v < 0 ? 0 : v * 10) + (c - '0'); outc((char)c); }
    else if (c == 13) return v;
    else return -1;
  }
}
static void say(cc *s) { outs("\033[24;1H\033[31m"); outs(s); outs("\033[K"); sum[23] = 0; con_flush(); hal_sleep(60); }
static void kill_(void) {               /* a part of the shell leaves the memory; when it is needed, it comes from the disk again */
  i16 p = asknum("PID to kill: ");
  if (p < 0) return;
  if (p >= NBK || p && !bankseg[p]) { say("No such process"); return; }
  if (!p || p == 10 || p == ME) { say("Operation not permitted: top needs it, too"); return; }
#ifndef HOST
  seg_put(bankseg[p]);
#endif
  bankseg[p] = bankuse[p] = 0;
}
B(c_top) {
  i16 i, c = 0; u8 it = 0, dl = 2, k; cc *p; char t[12]; u16 fr_;
  banklk = ME; memset(sum, 0, sizeof(sum)); nr = first = bysize = nch = bsy = 0; bat = !tty(1); sb_init(&b);
  for (i = 1; i < n; i++) {
    p = v[i]; if (*p != '-' || !p[1]) goto us;
    if (p[1] == 'b' && !p[2]) { bat = 1; continue; }
    if (p[1] != 'n' && p[1] != 'd') goto us;
    c = p[1]; p += 2; if (!*p) { if (++i >= n) goto us; p = v[i]; }
    if (!isnum(p) || (fr_ = (u16)atol_(p)) < 1 || fr_ > 250) goto us;
    if (c == 'n') it = (u8)fr_; else dl = (u8)fr_;
  }
  if (bat && !it) it = 1;
  for (nb = 0; nb < 160 && bi_name(nb, t); nb++) bk[nb] = bi_find(t) & 127;
#ifndef HOST
  con_flush(); fr.de = (u16)pb; exos(20); exv = fr.bc >> 8;
  for (i = 0; i < 255 && nch < 6; i++) { fr.a = (u8)i; if (exos(9) != 0xFB) ch[nch++] = (u8)i; }
  clk((u16)isr); hal_wait(); full = spinf(ME);
#else
  full = 1428; exv = 0x21;
#endif
  if (!bat) outs("\033[2J");
  for (;;) {
#ifndef HOST
    idl = idlem(full); k = icnt;
#else
    idl = 780;
#endif
    look(); show(); con_flush();
#ifndef HOST
    bsy = (u16)((u32)(u8)(icnt - k) * 1000 / ((u16)(u8)(icnt - k) + dl * 50 + 18));
#endif
    if (it && !--it || intr) break;
    for (fr_ = dl * 50; fr_; fr_--) {
      hal_sleep(1); con_brk(); if (intr) break;
      if ((c = con_poll()) < 0) continue;
      if (c == 'k' || c == 'K') { kill_(); break; }
      if (c == 's' || c == 'S') { bysize ^= 1; break; }
      if (c == 'd' || c == 'D') { i = asknum("Delay in seconds: "); if (i > 0) dl = i > 250 ? 250 : (u8)i; break; }
      if (c == ' ') break;
      if (c == 0xB0) { if (first) first--; break; }
      if (c == 0xB4) { first++; break; }
      if (c == 'q' || c == 'Q' || c == 27 || c == 3 || c == 0xFA) { intr = 0; goto out; }
    }
    if (intr) break;
  }
out:
#ifndef HOST
  clk(0);
#endif
  if (!bat) { outs("\033[2J"); }
  xf(b.p); banklk = 0; return 0;
us:
  xf(b.p); banklk = 0; errs("usage", "top", "[-b] [-n times] [-d seconds]"); return 2;
}
