/* paint: what paint.c (drawing, the keys) and paint2.c (files, the screen, colours, blocks) share */
__sfr __at (0xB1) P_1;
#define MAXH 256
#define NS 260                          /* the places that wait for fill() */
#define BW 46                           /* the width of the bars below: characters */
typedef struct {
  u8 m, at, sh, pb, cw, rb, np, bias, bord, col, br, mr, un, chg, tool, comp, us[2], nus, hh, hint; u16 pw, ph;      /* m: the mode for the Nick; at: two colours in 8 points; sh, pb: points in a byte; rb: bytes of a row */
  u16 row[MAXH], ar[MAXH]; u8 fb[16], ms[8], me[8], mk[8];      /* where the rows are, their colours (at); bytes full of a colour; from a point on, up to a point, the point */
  u16 cx, cy, ax, ay, d0, d1; u8 *t, *q, *fn; u16 tab, mtab, mbuf, stab, sbuf, kbuf, txt, tx2; u8 mn, bl;
  char s[BW + 2]; u16 bw, bh, bn; u8 bseg; i16 ox, oy; char msg[50]; u8 v0; u8 pre, anch, hole; char ed[2], file[76]; u16 vad, pbuf, tend;
} Pw;
extern Pw *pw_;
#define w pw_
enum { T_DRAW, T_LINE, T_BOX, T_FBOX, T_ELL, T_FELL, T_CUT, T_PUT, T_SPRAY };
#define SEG(a) (0xFC | (u8)((a) >> 14))
#define PT(a) ((u8 *)((a) & 0x3FFF | 0x4000))
#define MAP(a) u8 p1 = P_1; P_1 = SEG(a)
#define UNMAP P_1 = p1
void p_hls(u8 n); void p_stat(cc *m); void p_swat(void); void p_text(u16 a, cc *s); void p_loop(void); u8 p_ask(cc *q, char *b, u8 max); void p_keep(void);        /* paint.c */
void p_mix(u8 one); void p_help(void); cc *p_save(void); cc *p_cut(void); void p_putb(void); void p_flip(u8 v); void p_letters(char *s);     /* paint2.c: their messages are in w->msg */
