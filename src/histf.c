/* the rarely used half of the history (ed.c): writing the file, the command */
#include "sh.h"
#ifndef HOST
extern u8 hseg, hdirty; extern char *hmem; extern u16 hsz, hbeg, hend, hcnt;
static char *hfile(void) { return joinpath(vgets("HOME"), "bash.his"); }
static char *hb;                        /* the block that is read */
static u16 blk(u16 h) { u16 k = (h > hend ? hsz : hend) - h; if (k > 128) k = 128; if (!hseg) memcpy(hb, hmem + h, k); else far_rd(hseg, h, hb, k); return k; }
void BANKED(hist_save)(void) {
  Str *s; char *f; u16 h, k, i;
  if (!hdirty || !*vgets("HISTFILE")) return;
  f = hfile(); s = str_open(f, 1); xf(f);
  if (!s) return;
  hb = xm(128);
  for (h = hbeg; h != hend; ) {
    k = blk(h); for (i = 0; i < k; i++) if (!hb[i]) hb[i] = '\n';
    sputn(s, hb, k); h += k; if (h == hsz) h = 0;
  }
  xf(hb); str_close(s);
  hdirty = 0;
}
i16 BANKED(c_history)(i16 n, char **v) {
  u16 h, k, i, a, m = 0, c = 0; char t[8]; u8 nw = 1;
  if (n > 1 && eq(v[1], "-c")) { hbeg = hend = hcnt = 0; hdirty = 255; return 0; }
  if (n > 1 && eq(v[1], "-w")) { hdirty = 1; hist_save(); return 0; }
  if (n > 1) { m = (u16)atol_(v[1]); m = m < hcnt ? hcnt - m : 0; }
  hb = xm(128);
  for (h = hbeg; h != hend; ) {         /* m: so many lines are left out */
    k = blk(h); h += k; if (h == hsz) h = 0;
    for (i = 0; i < k; i++) {
      if (nw) { if (++c > m) { ltoa10(c, t); outpad(t, -5); outs("  "); } nw = 0; }
      a = i; while (i < k && hb[i]) i++;
      if (c > m && fd[1]) sputn(fd[1], hb + a, i - a);
      if (i < k) { nw = 1; if (c > m) nl(); }
    }
  }
  xf(hb); return 0;
}
#endif
