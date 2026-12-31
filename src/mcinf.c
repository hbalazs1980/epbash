/* mc: what the information panel shows (C-x i) */
#include "sh.h"
#ifndef HOST
#include "mc.h"
static void get(Pane *p, u16 i, Fe *e) { i = p->ix[i]; if (p->seg) far_rd(p->seg, i, e, ESZ); else memcpy(e, p->mem + i, ESZ); }
static void nv(Sb *b, cc *n, cc *v) { sb_s(b, n); sb_c(b, '\n'); sb_s(b, *v ? v : "-"); sb_c(b, '\n'); }
static void nn(Sb *b, cc *n, u32 v, cc *u) { char t[40]; ltoa10(v, t); strcat(t, u); nv(b, n, t); }
/* a vertical line of n points in the light grey ink (1) at the video address va, inside a segment */
static void bar(u16 va, u16 n) __naked {
  (void)va; (void)n;
  __asm
	in	a, (0xB1)
	push	af
	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ld	b, e
	ld	c, #0x10
	ld	de, #80
1$:	ld	(hl), c
	add	hl, de
	djnz	1$
	pop	af
	out	(0xB1), a
	ret
  __endasm;
}
void BANKED(mc_vl)(u8 k) {              /* list (mc.c) has drawn the lines between the columns in the colours of the files */
  static const u8 xs[4] = { 0, 16, 26, 39 }; u8 r, i; u16 a, b; Pane *p = pn + k;
  for (r = 0; r < ROWS && p->top + r < p->n; r++) {
    far_rd(0xFF, LPT - 4 + ((u16)(mcmb + 2 + r) << 4), &i, 1); if (!vfast || i != 0xF7) return;          /* (not a text line of 9 points) */
    far_rd(0xFF, LPT + ((u16)(mcmb + 2 + r) << 4), &a, 2);
    for (i = 0; i < 4; i++) {
      if (k == act && p->top + r == p->cur && (i == 1 || i == 2)) continue;       /* (the bar of the cursor) */
      b = a + xs[i] + (k ? 40 : 0);
      if ((b ^ (b + 640)) & 0xC000) { u8 y; for (y = 0; y < 9; y++, b += 80) bar(b, 1); } else bar(b, 9);
    }
  }
}
char *BANKED(mc_inf)(void) {            /* the information panel (C-x i): lines for qv.c, a name (with a space before it) and its value, or "-" */
  Pane *p = pn + act; Sb b, d; u32 x, y; u8 i; char t[4]; static cc *const n[] = { "read only ", "hidden ", "system ", 0, "directory ", "archive " };
  get(p, p->cur, &f1); sb_init(&b); sb_s(&b, "-\n"); nv(&b, " File", f1.e.name); if (f1.e.attr & A_DIR && !f1.e.size) nv(&b, " Size", "a directory"); else nn(&b, " Size", f1.e.size, " bytes");
  sb_init(&d); if (f1.e.date) { char *q = sdup("%Y-%m-%d %H:%M"); date_text(q, &d, f1.e.time, f1.e.date); xf(q); } { char *q = sb_done(&d); nv(&b, " Modified", q); xf(q); }
  sb_init(&d); for (i = 0; i < 6; i++) if (n[i] && f1.e.attr & 1 << i) sb_s(&d, n[i]); { char *q = sb_done(&d); nv(&b, " Attribs", q); xf(q); }
  sb_s(&b, "-\n"); nv(&b, " Directory", p->path); nn(&b, " Files", p->n, "");
  t[0] = up((u8)p->path[0]); t[1] = ':'; t[2] = 0;
  if (!fs_df(t[0] - '@', &x, &y)) { x >>= 10; y >>= 10; sb_s(&b, "-\n"); nv(&b, " Drive", t); nn(&b, " Total", x, " KB"); nn(&b, " Free", y, " KB"); }
  sb_s(&b, "-\n"); nn(&b, " Memory", heap_free(), " bytes free");
  return sb_done(&b);
}
#endif
