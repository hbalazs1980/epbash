/* asm: what the two banks share. The structure is on the heap */
#include "sh.h"
#define NTS 4                           /* segments for the labels (16 bits for an address) */
#define HMAX 256
#define SHEAD 7                         /* a label: next (2), scope (2), value (2), length, name */
#define DEEP 6                          /* files in each other (the first one is for the project) */
typedef struct {
  struct { Str *s; char *nm; u16 ln; } in[DEEP];
  Str *o, *ls, *hs, *hm;                /* the program, the listing, the segments of the labels and of the macros hang on hs and hm: an abort frees them */
  char *el;                             /* asm -e: the lines of ERRORS.ERR */
  char *tx, *mn;                        /* the last line of asm_feed: the wrong text; the name of the macro in it, */
  u16 ml, back, len, nsym;              /* the line in that; that many lines above; the length of the program */
  u16 *hsh, room, stp; char *tmem, *rec, *mm;   /* the hash heads, the labels when there is no segment for them, a buffer for one record, the macros without a segment */
  Str *fs; u16 la; u8 lk, ln, lm, pre; char lb[255];     /* asm_inc: the file and its length. asm_list: address, kind, bytes, made by a macro */
  u8 lv, eset, raw, np, nerr, kind, stop; char *fn;
  Str *im, *rw; u8 own, one;            /* the program and the lines to do again, see asm_re() */
  /* kind: 1 END, 2 INCLUDE of the file fn */
  char *ln_; u16 lcap, org; char *prj, *oa, *ob;       /* the line in work (its room) when the source is read into a segment; the project file; the program and the listing (whole paths) */
} AsmC;
void asm_init(AsmC *c);                 /* (asm.c; the others too) */
void asm_pass(AsmC *c, u8 n);
u8 asm_feed(AsmC *c, char *t, u8 n);          /* a line of the source. 0 or the error */
u8 asm_open(void);                      /* at the end of a pass: an error if a macro or an IF is still open */
u8 asm_re(AsmC *c, u16 *h, char *t);    /* a line once more. c->la, ln, lb: address and bytes */
void asm_done(AsmC *c, u8 ok);
u8 asm_inc(AsmC *c, char *q, u8 ps);    /* (asmo.c; the others too) opens the file q of an INCBIN in the second pass. q is on the heap, it is freed */
void asm_list(AsmC *c, char *t);        /* one line of the listing; t is freed */
u16 asm_room(AsmC *c);                  /* makes the store of the macros: its size */
