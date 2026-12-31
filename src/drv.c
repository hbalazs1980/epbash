/* the drives (df, the list of mc), the accented letters of the editors */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#ifdef HOST
B(c_df) {
  u32 t, f; char x[12];
  if (fs_df(1, &t, &f)) return 1;
  outln("Drive Name          Size K    Used K    Free K  Use%"); t >>= 10; f >>= 10;
  ltoa10(t, x); outpad("a:", 6); outpad("", 11); outpad(x, -9); ltoa10(t - f, x); outpad(x, -10); ltoa10(f, x); outpad(x, -10); outln("");
  return 0;
}
#else
#include "hal.h"
#include "mc.h"
extern u8 fs_seg, wdrv; void fldrv(u8 d); extern u8 fseg, dseg;

/* ---- the drives --------------------------------------------------- */
#define FLOPPY 1                        /* kinds: EXDOS numbers its own units first, then those of the SD card or the hard disk */
#define RAMD 2
u8 dk[27]; char (*dn)[12];    /* the kind of each drive (1 = A:), the names */
static u8 kindof(u8 d) {
  u8 p;
  fr.bc = (u16)d << 8; p = fish(22) ? d : (u8)fr.bc;    /* (ASSIGN may give another letter) */
  return p < 5 ? FLOPPY : p == 5 ? RAMD : CARD;
}
static u8 label(u8 d, char *t) {        /* the name of the disk; 1: it can't be read */
  u8 i;
  memset(kf, 0, 48); kf[0] = 0xFF; kf[6] = A_VOL; kf[7] = d; all(); pb[0] = 0; t[0] = 0;
  if (find()) return fs_err != 0xCF;
  memcpy(t, mf + 8, 11); for (i = 11; i && t[i - 1] == ' '; i--) ; t[i] = 0;
  return 0;
}
u8 BANKED(curd)(void) { return hal_exosvar(0, 71, 0); }
void BANKED(drives)(void) {              /* fills dk and dn: the card first; floppies are not touched */
  u8 d; u32 m;
  if (wdrv) fldrv(wdrv);                /* (an empty drive makes EXDOS forget what is not written yet) */
  fish(20); m = (u32)fr.de << 16 | fr.hl;
  dn = xm(27 * 12); memset(dk, 0, 27);
  for (d = 1; d < 27; d++, m >>= 1) {
    dn[d][0] = 0;
    if (!((u8)m & 1)) continue;
    dk[d] = kindof(d);
    if (dk[d] != FLOPPY && label(d, dn[d])) dk[d] = 0;
  }
}
static u8 space(u8 d, u32 *t, u32 *f) { u8 r = fs_df(d, t, f); *t >>= 10; *f >>= 10; return r; }
B(c_df) {
  u32 t, f; char b[4], x[12]; u8 d, one = 0, st = 0;
  if (n > 1) { if (!isal((u8)v[1][0])) { errs("usage", v[0], "[drive:]"); return 2; } one = up(v[1][0]) - '@'; }
  drives();
  if (!one && dk[d = curd()] == FLOPPY) { dk[d] = CARD; label(d, dn[d]); }
  if (one && dk[one] == FLOPPY) label(one, dn[one]);
  outln("Drive Name          Size K    Used K    Free K  Use%");
  for (d = 1; d < 27; d++) {
    if (one ? d != one : dk[d] < RAMD) continue;
    con_flush();
    if (space(d, &t, &f)) { b[0] = 'a' + d - 1; b[1] = ':'; b[2] = 0; errfs("df", b); st = 1; continue; }
    b[0] = 'a' + d - 1; b[1] = ':'; b[2] = 0; outpad(b, 6); outpad(dn[d], 11);
    ltoa10(t, x); outpad(x, -9); ltoa10(t - f, x); outpad(x, -10); ltoa10(f, x); outpad(x, -10); ltoa10(t ? (t - f) * 100 / t : 0, x); outpad(x, -5); outln("%");
    con_brk(); chkint();
  }
  xf(dn);
  return st;
}

/* ---- drawing (the codes of EXOS, see scrn.c) ---------------------- */
#define ob mc_ob
static u8 on, li;
static void of(void) { if (on) scr_put(ob, on); on = 0; }
static void oc(char c) { if (on >= 118) of(); ob[on++] = c; }
static void os(cc *s) { while (*s) oc(*s++); }
static void at(u8 y, u8 x) { if (on > 110) of(); oc(27); oc('='); oc(y + 33); oc(x + 33); }
static void ik(u8 n) { if (n == li) return; li = n; if (on > 110) of(); oc(27); oc('I'); oc(n); }
static void op(cc *s, u8 w) { for (; w && *s; w--) oc(*s++); for (; w; w--) oc(' '); }
static void opr(cc *s, u8 w) { u8 n = strlen(s); for (; w > n; w--) oc(' '); os(s); }
static void rep(char c, u8 n) { while (n--) oc(c); }
static i16 key(void) { i16 c; of(); ed_on = 1; c = con_key(); ed_on = 0; if (intr) { intr = 0; return 27; } return c; }

/* The free space, sector by sector: EXDOS counts a whole partition in one call, and the keys pressed meanwhile are lost */
static u8 rd(u8 d, u16 n, u8 *b) {      /* one sector */
  u8 e; fr.de = n; fr.hl = 0x100 | d; fr.ix = ((u16)b & 0x3FFF) | 0x4000; fseg = dseg; e = fish(18); fseg = 0; return e;
}
/* 0: ready, 1: the disk can't be read, 2: a key was pressed */
static u8 dfree(u8 d, u32 *t, u32 *f) {
  u8 *b = xm(512), *q, ph = 0, h = 0, c, spc, r = 0; u16 s, ns, left, fr0 = 0, i, e; u32 tot;
  if (rd(d, 0, b)) goto dos;
  spc = b[13]; ns = b[22] | (u16)b[23] << 8; s = b[14] | (u16)b[15] << 8; e = b[17] | (u16)b[18] << 8;
  tot = b[19] | (u16)b[20] << 8;        /* (above 32 MB EXDOS does not read the FAT by its number) */
  if (b[11] || b[12] != 2 || !spc || (spc & (spc - 1)) || !b[16] || b[16] > 2 || !ns || ns > 256 || !s || !e || !tot) goto dos;
  i = s + b[16] * ns + ((e + 15) >> 4); if (tot <= i) goto dos;
  tot = (tot - i) / spc; left = (u16)tot + 2;
  if (tot > 65524ul || (tot < 4085 && !memcmp(b + 54, "FAT16", 5)) || (u32)ns * 512 < (tot < 4085 ? (u32)left * 3 / 2 : (u32)left * 2)) goto dos;
  i = left;                             /* the first two entries are never 0 */
  for (; i; s++) {
    con_brk(); if (keysw || intr) { r = 2; goto out; }
    if (rd(d, s, b)) goto dos;
    q = b;
    if (tot < 4085) {                   /* 12 bits: three bytes are two entries, they may lie in two sectors */
      for (e = 512; e; e--) {
        c = *q++;
        if (!ph) { h = c; ph = 1; }
        else if (ph == 1) { if (!h && !(c & 15)) fr0++; if (!--i) break; h = c >> 4; ph = 2; }
        else { if (!h && !c) fr0++; if (!--i) break; ph = 0; }
      }
    } else for (e = 256; e; e--) { if (!*q && !q[1]) fr0++; q += 2; if (!--i) break; }
  }
  *t = tot * spc * 512; *f = (u32)fr0 * spc * 512;
  goto out;
dos:
  r = fs_df(d, t, f) != 0;
out:
  xf(b); return r;
}

/* the list of the drives in mc: the chosen letter or 0. The free space is filled in while no key is pressed */
#define DW 46
u8 BANKED(mc_drv)(void) {
  u8 d, i, k, h = 0, cur = 0, y, r = 0, dr[26]; u32 *sz = xm(26 * 8); u8 st[26]; i16 c; char t[12];
  at(22, 0); li = 0; ik(3); op("Reading the disks...", 78); of();
  drives();
  for (k = CARD; k; k--) for (d = 1; d < 27; d++) if (dk[d] == k && h < 16) { if (d == curd()) cur = h; st[h] = k == FLOPPY ? 2 : 0; dr[h++] = d; }
  if (!h) { xf(sz); xf(dn); return 0; }
  y = (18 - h) / 2; ik(5);
  for (i = 0; i < h + 3; i++) {
    at(y + i, 16); oc(' ');
    if (i && i < h + 2) { oc(B_V); rep(' ', DW); oc(B_V); } else { oc(i ? B_BL : B_TL); rep(B_H, DW); oc(i ? B_BR : B_TR); }
    oc(' ');
  }
  at(y, 34); os(" Drives "); at(y + 1, 18); os("    Name           Size K     Free K");
  at(22, 0); ik(3); op("The letter of a drive, or the arrows and ENTER", 78);
  for (;;) {
    for (i = 0; i < h; i++) {
      at(y + 2 + i, 18); ik(i == cur ? 1 : 5); d = dr[i];
      oc(' '); oc('@' + d); os(":  "); op(dk[d] == FLOPPY ? "(floppy disk)" : dk[d] == RAMD && !dn[d][0] ? "(RAM disk)" : dn[d], 13);
      if (st[i] == 1) { ltoa10(sz[i * 2], t); opr(t, 8); ltoa10(sz[i * 2 + 1], t); opr(t, 11); } else { os("        "); op(st[i] ? "" : "        ...", 11); }
      rep(' ', DW - 36); of();
      con_brk(); if (keysw) break;
    }
    con_brk();
    while (!keysw) {
      for (i = 0; i < h && st[i]; i++) ;
      if (i == h) break;
      k = dfree(dr[i], sz + i * 2, sz + i * 2 + 1); if (k == 2) break;    /* a key: at once */
      sz[i * 2] >>= 10; sz[i * 2 + 1] >>= 10; st[i] = k ? 2 : 1;
      at(y + 2 + i, 36); ik(i == cur ? 1 : 5);
      if (st[i] == 1) { ltoa10(sz[i * 2], t); opr(t, 8); ltoa10(sz[i * 2 + 1], t); opr(t, 11); } else op("  not readable", 19);
      of(); con_brk();
    }
    c = key();
    if (c == 13) { r = 'a' - 1 + dr[cur]; break; }
    if (c == 27 || c == 0xFA || c == K_DRV) break;
    if (c == 0xB0) cur = cur ? cur - 1 : h - 1;
    else if (c == 0xB4) cur = cur + 1 < h ? cur + 1 : 0;
    else if (c < 128 && isal((u8)c)) { r = lo((u8)c); break; }
  }
  xf(sz); xf(dn);
  return r;
}

/* ---- accented letters --------------------------------------------- */
/* In the line editor and in edit an accented letter is one byte, 80h-91h, as scr_put draws them: aeiooouuu, then the capitals.
   The text is UTF-8 outside. Bytes 80h-91h of other UTF-8 letters wait as 0Eh-1Fh.
   A pound sign of Linux (C2 A3) is 9Ah; the one of the machine is 23h; other bytes 9Ah wait as 0Bh */
static const u8 ac[] = { 0xA1, 0xA9, 0xAD, 0xB3, 0xB6, 0x91, 0xBA, 0xBC, 0xB1, 0x81, 0x89, 0x8D, 0x93, 0x96, 0x90, 0x9A, 0x9C, 0xB0 };    /* the second byte */
static u8 lead(u8 i) { if (i > 8) i -= 9; return i == 5 || i == 8 ? 0xC5 : 0xC3; }
u8 BANKED(acckey)(u8 c, u8 old) {       /* c: the key, ALT and a vowel; old: the letter it changes when it is pressed again (or 0). 0: no such key */
  static const u8 k[] = { 0x81, 0x85, 0x89, 0x8F, 0x95 }, f[] = { 0, 1, 2, 3, 6 }, m[] = { 1, 1, 1, 3, 3 }; u8 i, j;
  for (i = 0; i < 5; i++) if (k[i] == c) {
    j = old - 0x80; if (j >= 18) return 0x80 + f[i];
    c = j > 8 ? 9 : 0; j -= c + f[i];
    if (j >= m[i]) return 0x80 + f[i];
    if (++j == m[i]) { j = 0; c ^= 9; }
    return 0x80 + f[i] + c + j;
  }
  return 0;
}
u8 BANKED(utfin)(char *s) {             /* UTF-8 -> one byte, in its place. 1: it has bytes that would change when it is written back */
  char *d = s; u8 c, i, r = 0;
  while ((c = (u8)*s++) != 0) {
    if (c == 0xC3 || c == 0xC5) {
      for (i = 0; i < 18; i++) if (ac[i] == (u8)*s && lead(i) == c) break;
      if (i < 18) { *d++ = (char)(0x80 + i); s++; continue; }
    }
    if (c == 0xC2 && (u8)*s == 0xA3) { *d++ = (char)0x9A; s++; continue; }
    if (c == 0x0B || (c >= 0x0E && c < 0x20)) r = 1;
    if (c >= 0x80 && c < 0x92) c -= 0x72; else if (c == 0x9A) c = 0x0B;
    *d++ = (char)c;
  }
  *d = 0;
  return r;
}
char *BANKED(utfout)(cc *s) {           /* the other way (heap) */
  Sb b; u8 c;
  sb_init(&b);
  while ((c = (u8)*s++) != 0) {
    if (c >= 0x80 && c < 0x92) { c -= 0x80; sb_c(&b, (char)lead(c)); c = ac[c]; }
    else if (c == 0x9A) { sb_c(&b, (char)0xC2); c = 0xA3; }
    else if (c == 0x0B) c = 0x9A;
    else if (c >= 0x0E && c < 0x20) c += 0x72;
    sb_c(&b, (char)c);
  }
  return sb_done(&b);
}
#endif
