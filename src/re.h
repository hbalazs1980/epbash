/* the parts of a regular expression (regex.c, rare.c) */
typedef struct At { u8 op; u8 c; u8 min, max; struct Alt *alt; cc *set; u8 *bm; struct At *next; cc *nf; } At;  /* max 255 = no limit */
typedef struct Alt { struct Alt *next; At *first; } Alt;
typedef struct Cont { struct Cont *up; At *grp; u8 cnt; cc *st; u16 oso; } Cont;
