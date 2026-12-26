#undef B_V
#undef B_H
#undef B_TL
#undef B_TR
#undef B_BL
#undef B_BR
#undef B_L
#undef B_R
#define B_V '\x92'                       /* the frame characters that are there besides [ ] { } | (scrn.c) */
#define B_H '\x93'
#define B_TL '\x94'
#define B_TR '\x95'
#define B_BL '\x96'
#define B_BR '\x97'
#define B_L '\x98'
#define B_R '\x99'
/* shared by mcv.c (the viewer) and mcv2.c (its dialogs, the names of the files, the ruler) */
typedef struct {                        /* what is kept from one file to the next, as in the real one */
  u8 hx, unw, raw, fmt, rul, type, cs, back, word, gt; char pat[62];
} Vp;
typedef struct { u32 o; u8 v; } Ch;
/* on the heap: what both banks get to see */
typedef struct { Vp v; char cell[82]; u8 ink[82]; u32 rs[24]; char in[62]; u8 ss, all, ed; char *a; u32 num; Ch *ch; u8 nch; u8 *pt; u8 pln; u16 left; u8 b[512]; } Mv;
enum { V_SEARCH, V_GOTO, V_HELP, V_NOFND, V_STOP, V_QUIT, V_NOED, V_FULL, V_ERR, V_PREP, V_NEXT, V_LAST, V_RULER, V_SAVE, V_CONT, V_CONTE, V_KEYS };
u8 mcv_dlg(u8 k, Mv *w);                /* a dialog: 0-n the button, 255 ESC; V_PREP and the rest: see there. w->all: everything must be drawn */
u8 mcview(cc *f, Str *s, u32 z, u8 fl, u32 line);
