/* hal for the Enterprise 128: EXOS console, EXDOS files through FISH, banks */
#include "sh.h"
#include "hal.h"
#ifndef HOST
extern u8 selfk[48], selfm[48], fseg, dseg, curbank;
extern struct { u32 off; u16 size; } banktab[NBK]; extern u8 buildid[8], bankseg[NBK], bankuse[NBK];
void hal_exit2(void); void hal_go(void); void hal_wait(void);
#include "../build/version.inc"
#define CV 41
#define CK 42
u8 fs_err; volatile u8 intr;
u8 ta[32]; static u8 tax; u8 keysw;            /* typed ahead */
u32 t0;

/* ---- console ------------------------------------------------------ */
void con_write(cc *p, u16 n) { fr.a = CV; fr.bc = n; fr.de = (u16)p; exos(8); }
static u8 kready(void) { fr.a = CK; fr.bc = 0; exos(9); return !(u8)fr.bc; }
static u8 kread(void) { fr.a = CK; exos(5); return fr.bc >> 8; }
static void kpoll(void) {
  u8 c;
  while (keysw < 32 && kready()) {
    c = kread();
    if (c == 3) { intr = 1; keysw = 0; } else { ta[(tax + keysw) & 31] = c; keysw++; }
  }
}
i16 con_poll(void) {
  u8 c;
  kpoll();
  if (!keysw) { c = bankseg[10] ? scr_cur(3) : 0; return c ? c : -1; }     /* (pictures may have taken the segment of that bank) */
  c = ta[tax]; tax = (tax + 1) & 31; keysw--;
  return c;
}
i16 con_key(void) {
  u8 c;
  if (keysw) return con_poll();
  scr_cur(1);
  while (!kready()) { hal_wait(); if ((c = scr_cur(2)) != 0) goto out; }      /* the joystick, the screen saver */
  c = kread();
out:
  scr_cur(0); return c;
}
void con_brk(void) { kpoll(); }
void con_getpos(u8 *y, u8 *x) {
  con_write("\033?", 2);
  fr.a = CV; exos(5); *y = (fr.bc >> 8) - 33;
  fr.a = CV; exos(5); *x = (fr.bc >> 8) - 33;
}
u8 hal_exosvar(u8 op, u8 n, u8 v) { fr.bc = (u16)op << 8 | n; fr.de = (u16)v << 8; exos(16); return fr.de >> 8; }
static u8 vopen(cc *n, u8 ch) { strcpy(pb + 1, n); pb[0] = strlen(n); fr.a = ch; fr.de = (u16)pb; return exos(1); }
static void console(void) {
  u8 i;
  hal_exosvar(1, 22, 2); hal_exosvar(1, 23, 0); hal_exosvar(1, 24, 40); hal_exosvar(1, 25, 24);
  hal_exosvar(1, 8, 1);                 /* STOP = Ctrl-C */
  if (vopen("VIDEO:", CV) || vopen("KEYBOARD:", CK)) hal_exit2();
  con_write("\033C\0\377\0\222\0\266\0\333\033S\033O", 14);
  fr.a = CV; fr.bc = 0x0101; fr.de = 24 * 256 + 1; exos(11);
  for (i = 0; i < 16; i++) {            /* F1..F8 = F1h.., with SHIFT F9h.. */
    pb[0] = 1; pb[1] = 0xF1 + i; if (i == 15) pb[1] = 0xF0;
    fr.a = CK; fr.bc = 0x0800 | i; fr.de = (u16)pb; exos(11);
  }
}
void conclose(void) { fr.a = CK; exos(3); fr.a = CV; exos(3); }

/* ---- segments, banks ---------------------------------------------- */
static u8 segnew(void) {
  u8 r = exos(24), s = (u8)fr.bc;
  if (!r) return s;
  if (r == 0x7F) { fr.bc = s; exos(25); }
  return 0;
}
void seg_put(u8 s) { fr.bc = s; exos(25); }
u16 seg_get(void) {                     /* some room is left for the code banks */
  u8 i, k = 1;
  for (i = 1; i < NBK && k < 7; i++) if (!bankseg[i]) k++;      /* (nobody needs all of them at once, and they can give way) */
  fr.de = (u16)pb; exos(20);
  if ((u8)pb[1] <= k && !str_yield()) return 0;
  return segnew();
}
u8 banklk;                              /* this bank has something to keep, too (asm) */
u8 seg_force(void) {                    /* for the window of unzip: the segment of another code bank */
  u8 k, s, r;
  for (r = 0; r < 2; r++) for (k = 1; k < NBK; k++) if ((s = bankseg[k]) != 0 && k != 10 && k != curbank && k != banklk) {
    if (!r && bankuse[k]) { bankuse[k] = 0; continue; }     /* (rather one that was not needed lately) */
    bankseg[k] = 0; return s;
  }
  return segnew();                      /* (no bank to take: seg_get only kept the free ones for them) */
}
u16 seg_mc(void) {                      /* for the lists and the picture of mc: from 256 KB up, also when the code banks used so far have taken all the memory */
  u16 g = seg_get(); u8 k, n;
  if (g) return g;
  n = (u8)pb[1]; for (k = 1; k < NBK; k++) if (bankseg[k]) n++;       /* what the code has, and what is free */
  return n < 9 ? 0 : pb[1] ? segnew() : seg_force();
}
static void fatal(cc *s) {
  con_write(s, strlen(s));
  con_write("\r\n(key)", 7); kread(); conclose(); hal_exit2();
}
static u8 rself(u8 b, u16 n, u16 to) {   /* a part of BASH.COM */
  memcpy(selfm + 0x28, &banktab[b].off, 4);
  fr.bc = n; fr.de = (u16)selfm; fr.ix = to;
  n = fish(15); fseg = 0; return n;
}
u8 wdrv;                                /* a file was written on this drive since its last flush */
static u8 lost;                         /* the error of such a write that came at the load of a bank: fldrv tells it */
static u8 mark[7]; u8 selfgone;          /* BASH.COM was emptied or deleted (looking at the end mark costs a seek on a floppy) */
static u8 other(void) { fseg = dseg; return rself(0, 7, ((u16)mark & 0x3FFF) | 0x4000) || memcmp(mark, buildid, 7); }       /* not our file (any more) */
void bank_load(u8 b) {
  static u8 hand; u8 s = segnew(), k;
  if (!s) {                             /* the memory is full: drop another bank */
    for (k = 0; k < 4 * NBK; k++) {   /* (the first time around only clears the marks; two rounds at the end for the screen) */
      if (++hand >= NBK) hand = 1;
      if (!bankseg[hand] || hand == b || (hand == 10 && k < 2 * NBK) || hand == banklk) continue;       /* (the screen stays if it can) */
      if (bankuse[hand]) { bankuse[hand] = 0; continue; }
      s = bankseg[hand]; bankseg[hand] = 0; break;
    }
    if (!s) fatal("BASH: out of memory");
  }
  for (;;) {
    k = selfgone && other();
    if (!k) { fseg = s; k = rself(b, banktab[b].size, 0x4000); }
    if (!k) break;
    if (wdrv && !lost) { lost = k; continue; }
    con_write("\r\nBASH.COM ?", 12); kread();   /* the disk was changed: try again */
  }
  bankseg[b] = s; bankuse[b] = 1;
}

/* ---- files -------------------------------------------------------- */
u8 setp(cc *p, char *d) {               /* our path -> an EXDOS path in page 0 */
  u8 n = 0, dot_ = 0;
  for (; *p; p++) {
    if (n > 126) { fs_err = 0xA8; return 1; }
    if (*p == '.' && (!n || d[n - 1] == BS || d[n - 1] == ':')) dot_ = 1;
    d[n++] = *p == '/' ? BS : *p;
  }
  d[n] = 0;
  if (dot_) norm(d);                    /* . and .. (EXDOS has none in the root) */
  return 0;
}
u8 er(u8 e) { if (e) fs_err = e; return e; }
/* only the drive of the file in kf: with "all" a drive without a disk would stop the flush of the others */
u8 fldrv(u8 d) { u8 e; if (d == wdrv) wdrv = 0; fr.bc = (u16)d << 8; e = fish(14) | lost; lost = 0; return e; }     /* (a write protected disk tells it only here, not at the delete or the rename) */
u8 flush(void) { return er(fldrv(kf[7])); }
/* parse the path in pb into kf (whole: everything is a directory path) */
u8 pflags;
u8 parse(u8 whole) {
  u8 e;
  memset(kf, 0, 48); kf[0] = 0xFF; kf[6] = 0x16;
  fr.bc = whole; fr.de = (u16)kf; fr.hl = (u16)pb;
  e = fish(1);
  pflags = fr.bc >> 8;
  if (!e && (u8)fr.bc) e = 0xA6;        /* something was left over */
  if (wdrv && kf[7] != wdrv) fldrv(wdrv);  /* EXDOS throws the unwritten FAT away if there is no disk in the other drive */
  return er(e);
}
u8 find(void) { fr.bc = (u16)mf; fr.de = (u16)kf; fr.hl = (u16)pb; return er(fish(4)); }
static void ent(u8 *m, Ent *e) __naked {     /* every entry of a listing comes here, so by hand */
  (void)m; (void)e;
  __asm
	push	de
	ld	bc, #8
	add	hl, bc
	ld	b, #11
1$:	ld	a, b
	cp	#3
	jr	nz, 2$
	ld	a, (hl)
	cp	#32
	jr	z, 2$
	ld	a, #46
	ld	(de), a
	inc	de
2$:	ld	a, (hl)
	inc	hl
	cp	#32
	jr	z, 4$
	cp	#65
	jr	c, 3$
	cp	#91
	jr	nc, 3$
	or	#32
3$:	ld	(de), a
	inc	de
4$:	djnz	1$
	xor	a
	ld	(de), a
	pop	de
	ex	de, hl		; HL = e, DE = m + 19
	ld	c, #13		; (B = 0)
	add	hl, bc
	ld	a, (de)
	ld	(hl), a		; the attribute
	inc	hl
	ex	de, hl
	ld	c, #17
	add	hl, bc
	ld	c, #4
	ldir			; the size
	ld	bc, #-10
	add	hl, bc
	ld	bc, #4
	ldir			; the time and the date
	ret
  __endasm;
}
__sfr __at (0xB2) PB2;
/* the texts at m + ix[] (seg: in that segment, m = 8000h) get into order. Here, because no code bank may be in page 2 then */
void ixsort(u8 seg, char *m, u16 *ix, u16 n) {
  u16 g, i, j, t; u16 *q; char *a; u8 o = PB2;
  if (seg) PB2 = seg;
  for (g = 1; g < n / 3; g = g * 3 + 1) ;
  for (; g; g /= 3) for (i = g; i < n; i++) {
    q = ix + i; t = *q; a = m + t;
    for (j = i; j >= g; j -= g) { u16 *r = q - g; if (strcmp(m + *r, a) <= 0) break; *q = *r; q = r; }
    *q = t;
  }
  PB2 = o;
}
void all(void) { memset(kf + 8, '?', 11); }
/* pb -> the entry in mf; 2 = a directory without an entry (root, ., ..) */
static u8 lookup(void) {
  u8 e;
  if (parse(0)) return 1;
  if ((pflags & 0x18) && !(pflags & 0x40)) {
    if (pflags & 0x20) { fs_err = 0xCF; return 1; }
    return find() ? 1 : 0;
  }
  if (parse(1)) return 1;
  all(); e = find();
  if (e && e != 0xCF) return 1;
  return 2;
}
static u8 look(cc *p) {
  u8 n;
  if (setp(p, pb)) return 1;
  n = strlen(pb);
  if (n > 1 && pb[n - 1] == BS && pb[n - 2] != ':') pb[n - 1] = 0;
  return lookup();
}
u8 fs_stat(cc *p, Ent *e) {
  u8 r = look(p);
  if (r == 1) return 1;
  if (!r) { ent(mf, e); return 0; }
  memset(e, 0, sizeof(Ent)); e->attr = A_DIR; e->name[0] = '.';
  return 0;
}
u8 fs_opendir(Dir *d, cc *p) {
  u8 e;
  if (setp(p, pb) || parse(1)) return 1;
  all(); strncpy(d->path, pb, 65); d->path[65] = 0;
  e = find();
  d->first = e ? 0 : 1;
  if (e && e != 0xCF) return 1;
  memcpy(d->kfcb, kf, 48);
  return 0;
}
u8 fs_readdir(Dir *d, Ent *e) {         /* at the end d->first is 0, or 3 after an error of the disk */
  u8 r;
  if (d->first == 1) {                  /* mf may be old: once more */
    strcpy(pb, d->path); memcpy(kf, d->kfcb, 48);
    if (parse(1)) return 0;
    all(); if ((r = find()) != 0) goto end;
    d->first = 2;
  } else if (d->first == 2) {
    memcpy(kf, d->kfcb, 48); fr.bc = (u16)mf; fr.de = (u16)kf;
    if ((r = fish(5)) != 0) goto end;
  } else return 0;
  memcpy(d->kfcb, kf, 48);
  for (;;) {
    if (mf[8] != '.' && !(mf[0x13] & A_VOL)) { ent(mf, e); return 1; }
    fr.bc = (u16)mf; fr.de = (u16)kf;
    if ((r = fish(5)) != 0) goto end;
    memcpy(d->kfcb, kf, 48);
  }
end:
  d->first = r == 0xCF ? 0 : 3; return 0;
}
Fh *fh[12];
u8 busyh;
/* Is the file of kf open for writing? Its entry and its clusters are in our FCB then: when the file is created again, deleted or
   renamed, the FCB would write over clusters which belong to another file by that time. The same name in the same sector of a
   directory is the same file (the number of the entry is at 20h in EXDOS 1.x, but at 22h in 3.0). */
u8 busy(void) {
  u8 h; u8 *k;
  for (h = 0; h < 12; h++) if (fh[h] && fh[h]->mode) {
    k = fh[h]->k;
    if (k[7] == kf[7] && !memcmp(k + 8, kf + 8, 11) && !memcmp(k + 0x1D, kf + 0x1D, 2)) { busyh = h; fs_err = FE_OPEN; return 1; }
  }
  return 0;
}
i16 fs_open(cc *p, u8 mode) {
  u8 i, r, h; Fh *f;
  for (h = 0; h < 12; h++) if (!fh[h]) break;
  if (h == 12) { fs_err = 0xAE; return -1; }
  if (mode == 5) { mode = 0; goto op; }  /* the file which fs_readdir, fs_stat has found just now: no search */
  if (setp(p, pb)) return -1;
  if (mode == 0 || mode == 2 || mode == 4) {
    r = lookup();
    if (r == 2 || (!r && mf[0x13] & A_DIR)) { fs_err = 0x98; return -1; }
    if (r && (mode != 2 || fs_err != 0xCF)) return -1;
    if (r && setp(p, pb)) return -1;
    if (mode && !r && busy()) return -1;
  } else { r = 1; for (i = 0; i < 12; i++) if ((fh[i] && fh[i]->mode) || (*basen(p) | 32) == 'b') { if (!lookup() && gone() || setp(p, pb)) return -1; break; } }
  if (mode && !r && mf[0x13] & A_RO) { fs_err = 0xA7; return -1; }
  if (r) {                              /* create */
    if (parse(0)) return -1;
    if (!(pflags & 0x18)) { if (parse(1) || (all(), !find()) || fs_err == 0xCF) fs_err = 0xA6; return -1; }
    fr.bc = (u16)mf; fr.de = (u16)kf; fr.hl = (u16)pb;
    if (er(fish(6))) return -1;
    wdrv = kf[7];                       /* (its entry in the directory is not on the disk yet either) */
  }
op:
  fr.de = (u16)mf; fr.hl = (u16)kf;
  if (er(fish(12))) return -1;
  if (mode == 2) memcpy(mf + 0x28, mf + 0x17, 4);
  f = xkeep(xm(sizeof(Fh)));            /* (permanent: fs_sweep closes it, not the sweep of the heap) */
  memcpy(f->k, kf, 48); memcpy(f->m, mf, 48); f->mode = mode;
  fh[h] = f; (void)i;
  return h;
}
u8 fs_seg;                              /* the data are in this segment, not in ours */
void fs_keep(u8 h) { fh[h]->mode = 1; }  /* a scratch file (3) stays after all */
static i16 rw(u8 h, const void *b, u16 n, u8 fn) {
  u8 e; Fh *f = fh[h];
  memcpy(mf, f->m, 48);
  fr.bc = n; fr.de = (u16)mf; fr.ix = ((u16)b & 0x3FFF) | 0x4000;  /* the buffer is seen through page 1 */
  fseg = fs_seg ? fs_seg : dseg;
  e = fish(fn); fseg = 0;
  memcpy(f->m, mf, 48);
  if (fn == 16) wdrv = f->k[7];
  if (e && (fn == 16 || !fr.bc && (e == 0xA4 || (e > 0xB0 && e < 0xC0)))) { fs_err = e; return -1; }  /* (when it reads: not the end of file) */
  return fr.bc;
}
i16 fs_read(u8 h, void *b, u16 n) { return rw(h, b, n, 15); }
i16 fs_write(u8 h, const void *b, u16 n) { return rw(h, b, n, 16); }
void fs_seek(u8 h, u32 pos) { memcpy(fh[h]->m + 0x28, &pos, 4); }
void fs_back(u8 h, u16 n) { *(u32 *)(fh[h]->m + 0x28) -= n; }
u8 fs_close(u8 h) {
  Fh *f = fh[h]; u8 e = 0;
  if (!f) return 0;
  fh[h] = 0;
  if (f->mode) {
    memcpy(mf, f->m, 48); memcpy(kf, f->k, 48);
    fr.de = (u16)mf; fr.hl = (u16)kf;
    e = er(fish(13));
    if (f->mode == 3) { fr.de = (u16)mf; fr.hl = (u16)kf; fish(8); }
    e |= flush();
  }
  xf(f);
  return e;
}
u8 look1(cc *p) { u8 r = look(p); if (r == 2) fs_err = 0x9E; return r; }
/* ---- time, the rest ----------------------------------------------- */
void hal_sleep(u16 n) { while (n--) { hal_wait(); if (!(n & 7)) { kpoll(); if (intr) return; } } }
static u8 allfree(void) {               /* everything is given back; 0 = done */
  u8 i;
  fs_sync(1);
  for (i = 1; i < NBK; i++) if (bankseg[i]) { seg_put(bankseg[i]); bankseg[i] = 0; }
  conclose();
  return 0;
}
u8 hal_ext(cc *s) {
  u8 n = strlen(s), r;
  if (n > 126) return 1;
  fs_sync(0); dwr = 1;
  strcpy(pb + 1, s); pb[0] = n;
  if (!memcmp(s, "LOAD ", 5) || eq(s, "BASIC")) { allfree(); hal_go(); }
  fr.bc = 0; fr.de = (u16)pb;
  r = exos(26);
  if (!r && (u8)fr.bc) r = 1;           /* nobody took it */
  return r;
}
void hal_exit(void) { allfree(); hal_exit2(); }
extern char selfn[]; extern char *selfp;
static u8 self(char *p) {
  selfp = p;
  strcpy(pb, p);
  if (parse(0) || find()) return 0;
  memcpy(selfk, kf, 48); memcpy(selfm, mf, 48);
  fr.de = (u16)selfm; fr.hl = (u16)selfk;
  if (fish(12)) return 0;
  return !other();
}
void hal_init(void) {
  u8 d;
  bank_reset();
  console();
  strcpy(pb, "\006EXDOS\375"); fr.bc = 0; fr.de = (u16)pb; exos(26);
  fiy = (u8 *)fr.de;
  if ((u16)fiy < 0x8000u) fatal("BASH: EXDOS is needed");
  hal_exosvar(1, 75, CK); hal_exosvar(1, 76, CV); hal_exosvar(1, 77, CK); hal_exosvar(1, 78, CV);
  /* our own file (the same build): the current directory, \\ and \\BIN of this drive, then F: to Z: (the partitions of the SD card), A: to E: */
  if (self(selfn + 7) || self(selfn + 6) || self(selfn + 2)) return;
  for (d = 0; d < 26; d++) {
    selfn[4] = selfn[0] = d < 21 ? 'F' + d : 'A' - 21 + d;
    selfn[5] = ':'; if (self(selfn + 4)) return;
    selfn[4] = 'I'; selfn[5] = 'N'; if (self(selfn)) return;
  }
  fatal("BASH: put BASH.COM into \\ or \\BIN");
}
#endif
