/* keytest: the keyboard on the screen, every key that is pressed lights up; the joysticks */
#include "sh.h"
#define B(f) i16 BANKED(f)(i16 n, char **v)
#ifdef HOST
B(c_keytest) { (void)n; (void)v; return 1; }
#else
#include "hal.h"
/* v goes to port B5 (its low 4 bits: a row); the row comes in L, the joystick lines of it (port B6) in H; 0 = pressed */
static u16 krow(u8 v) __naked {
  (void)v;
  __asm
	di
	out	(0xB5), a
	in	a, (0xB6)
	ld	d, a
	in	a, (0xB5)
	ei
	ld	e, a
	ret
  __endasm;
}
/* a line of the keyboard: where it is, then code (row * 8 + bit), the text on the key ("" and more: its place is wider) */
typedef struct { u8 y, x, k; cc *t; } Key;
static const Key ks[] = {
  { 3, 7, 0x27, " F1 " }, { 3, 12, 0x26, " F2 " }, { 3, 17, 0x22, " F3 " }, { 3, 22, 0x20, " F4 " }, { 3, 27, 0x24, " F5 " }, { 3, 32, 0x23, " F6 " }, { 3, 37, 0x25, " F7 " }, { 3, 42, 0x21, " F8 " },
  { 3, 53, 0x38, " STOP " }, { 3, 60, 0x3C, " HOLD " },
  { 5, 2, 0x1F, " ESC " }, { 5, 8, 0x19, " 1 " }, { 5, 12, 0x1E, " 2 " }, { 5, 16, 0x1D, " 3 " }, { 5, 20, 0x1B, " 4 " }, { 5, 24, 0x1C, " 5 " }, { 5, 28, 0x1A, " 6 " }, { 5, 32, 0x18, " 7 " }, { 5, 36, 0x28, " 8 " },
  { 5, 40, 0x2A, " 9 " }, { 5, 44, 0x2C, " 0 " }, { 5, 48, 0x2B, " - " }, { 5, 52, 0x2D, " ^ " }, { 5, 56, 0x2E, " ERASE " },
  { 7, 2, 0x17, " TAB  " }, { 7, 9, 0x11, " Q " }, { 7, 13, 0x16, " W " }, { 7, 17, 0x15, " E " }, { 7, 21, 0x13, " R " }, { 7, 25, 0x14, " T " }, { 7, 29, 0x12, " Y " }, { 7, 33, 0x10, " U " }, { 7, 37, 0x48, " I " },
  { 7, 41, 0x4A, " O " }, { 7, 45, 0x4C, " P " }, { 7, 49, 0x4B, " @ " }, { 7, 53, 0x4D, " [ " }, { 7, 57, 0x3E, " ENTER " },
  { 9, 2, 0x0F, " CTRL " }, { 9, 10, 0x0E, " A " }, { 9, 14, 0x0D, " S " }, { 9, 18, 0x0B, " D " }, { 9, 22, 0x0C, " F " }, { 9, 26, 0x0A, " G " }, { 9, 30, 0x08, " H " }, { 9, 34, 0x30, " J " }, { 9, 38, 0x32, " K " },
  { 9, 42, 0x34, " L " }, { 9, 46, 0x33, " ; " }, { 9, 50, 0x35, " : " }, { 9, 54, 0x36, " ] " }, { 9, 60, 0x09, " LOCK " },
  { 11, 2, 0x07, " SHIFT " }, { 11, 10, 0x01, " \\ " }, { 11, 14, 0x06, " Z " }, { 11, 18, 0x05, " X " }, { 11, 22, 0x03, " C " }, { 11, 26, 0x04, " V " }, { 11, 30, 0x02, " B " }, { 11, 34, 0x00, " N " }, { 11, 38, 0x40, " M " },
  { 11, 42, 0x42, " , " }, { 11, 46, 0x44, " . " }, { 11, 50, 0x43, " / " }, { 11, 54, 0x45, " SHIFT " },
  { 13, 10, 0x3F, " ALT " }, { 13, 16, 0x46, "            SPACE            " }, { 13, 53, 0x47, " INS " }, { 13, 59, 0x41, " DEL " },
  { 15, 34, 0x3B, " up " }, { 17, 34, 0x39, " down " }, { 16, 27, 0x3D, " left " }, { 16, 41, 0x3A, " right " }
};
#define NK (sizeof(ks) / sizeof(ks[0]))
static void at(u8 y, u8 x) { outs("\033["); outn(y + 1); outc(';'); outn(x + 1); outc('H'); }
static void key(u8 i, u8 st) {          /* st: 0 not yet, 1 was pressed, 2 is pressed */
  const Key *q = ks + i;
  at(q->y, q->x); outs(st == 2 ? "\033[0;7m" : st ? "\033[33m" : "\033[36m"); outs(q->t); outs("\033[0m");
}
static cc *const dir[] = { "right", "left", "down", "up" };
static void joy(u8 y, cc *t, u8 m) {     /* m: bits 0-3 right left down up, 4-6 the buttons; 1 = pressed */
  u8 i; char b[2];
  at(y, 2); outs(t); b[1] = 0;
  for (i = 0; i < 7; i++) { outc(' '); if (m & 1 << i) outs("\033[7m"); if (i < 4) outs(dir[i]); else { outs("button "); b[0] = i - 3 + '0'; outs(b); } outs("\033[0m"); }
}
B(c_keytest) {
  u8 now[10], was[10], j1, j2, o1 = 0, o2 = 0, b5, i, r, x, seen = 0, hold = 0, os = 255; u16 w;
  (void)v;
  if (n > 1) { errs("usage", "keytest", 0); return 2; }
  if (!tty(1)) { errs("keytest", "not a terminal", 0); return 1; }
  memset(now, 0, 10); memset(was, 0, 10);
  outs("\033[2J\033[H\033[33mkeytest\033[0m  Press every key: the good ones turn yellow. Hold ESC to quit.");
  for (i = 0; i < NK; i++) key(i, 0);
  joy(20, "Joystick 1:", 0); joy(21, "Joystick 2:", 0);
  at(18, 2); outs("The joystick of the machine is the same as the arrows. Press HOLD twice.");
  for (;;) {
    if (seen != os) { os = seen; at(23, 2); outn(seen); outs(" of "); outn(NK); outs(seen == NK ? " keys worked: every key is good.   " : " keys worked   "); }
    con_flush(); hal_sleep(1); intr = 0;
    j1 = j2 = 0;
    for (r = 0; r < 10; r++) {
      far_rd(0xFF, 0x3FFF, &b5, 1);     /* what EXOS keeps on the port */
      w = krow((b5 & 0xF0) | r); krow(b5); x = ~(u8)w; w = ~w >> 8;
      if (r == 0) j1 |= ((u8)w & 7) << 4; else if (r < 5) { if ((u8)w & 1) j1 |= 1 << (r - 1); }
      else if (r == 5) j2 |= ((u8)w & 7) << 4; else if ((u8)w & 1) j2 |= 1 << (r - 6);
      if (x == now[r]) continue;
      for (i = 0; i < NK; i++) if (ks[i].k >> 3 == r) {
        b5 = 1 << (ks[i].k & 7);
        if (!((x ^ now[r]) & b5)) continue;
        if (x & b5 && !(was[r] & b5)) { was[r] |= b5; seen++; }
        key(i, x & b5 ? 2 : 1);
      }
      now[r] = x;
    }
    if (j1 != o1) joy(20, "Joystick 1:", o1 = j1);
    if (j2 != o2) joy(21, "Joystick 2:", o2 = j2);
    while (con_poll() >= 0) ;           /* (nothing of this is typed into the shell) */
    if (now[3] & 0x80) { if (++hold > 60) break; } else hold = 0;
  }
  do { krow(3); far_rd(0xFF, 0x3FFF, &b5, 1); w = krow((b5 & 0xF0) | 3); krow(b5); hal_sleep(1); } while (!((u8)w & 0x80));
  while (con_poll() >= 0) ;
  intr = 0; outs("\033[2J\033[H"); outn(seen); outs(" of "); outn(NK); outs(" keys worked"); nl();
  if (seen < NK) {
    outs("Not pressed:"); for (i = 0; i < NK; i++) if (!(was[ks[i].k >> 3] & 1 << (ks[i].k & 7))) { cc *p = ks[i].t; outc(' '); for (; *p; p++) if (*p != ' ') outc(*p); }
    nl();
  }
  return seen < NK;
}
#endif
