/* basc: the compiler for IS-BASIC programs. bascx.c: the words of the line, the names, the expressions, the bytes that come out; bascs.c: the
   statements; basc.c: the command, the files, the messages; bascr.c: the runtime library (src/rt/basrt.s). The structure is on the heap */
#include "sh.h"
#include "../build/rt.inc"
#define NBLK 24
#define HSH 32
#define NLSEG 1
#define NAMEL 31
/* what a name is */
enum { K_NEW, K_VAR, K_ARR, K_FUN, K_HAN };
typedef struct Sym {
  struct Sym *nx;
  u8 k, s, cap, np;                     /* kind, 1 = text, longest length of a text, parameters */
  u16 a;                                /* the address: variable, function */
  u16 fix;                              /* a function or a handler that has no address yet: its calls, one behind the other */
  u16 ln; u8 dim;                       /* subscripts */
  char *pk;                             /* the kinds of the parameters: n s, REF: N S */
  char nm[];
} Sym;
typedef struct { u8 t; u16 a, x, y; Sym *s, *l; u8 f; u16 ln; } Blk;       /* a block: kind, the address of its beginning, the jumps out of it (x: to the end, y: to the next part) */
typedef struct { u16 fx; Sym *f, *r; u8 np, n; Sym *l[40]; u8 rf[40]; } Def;    /* the DEF in work: its result, the locals, REF */
typedef struct Bc {
  Sym *sy; u8 *dl; u16 nh; u8 ob, var;               /* the DATA lines (bits); hidden names */
  u16 dt0, bad, ltab; Sym *mt;       /* the first DATA; the line number that does not exist; the table of the lines; A, B = value: the value */
  Str *sg; char *ln, *p;                /* its segments are the program (3) and the lines; the line, the place in it */
  u8 tk, tl; char tb[34]; char sb[258]; u8 nv[6];       /* the word: its kind, as text; a text; a number */
  char *tp;                             /* where the word begins */
  u16 lno, flno, code; u8 err, nerr;             /* number of the line, the line in the file */
  Sym *hs[HSH];
  u8 *cs; u16 pc, pb; u8 cn; char cb[128];    /* the code: segments, the address of the next byte, of the buffer */
  u8 lsg; u16 nl, li;                   /* the lines: segment, how many, the one in work */
  u16 vtop, dat, stab;                  /* the lowest variable; the last jump of the DATA; */
  Blk b[NBLK]; u8 nb; Def *d;
  u16 ct, cf; u8 fl, usd, hnd, own;     /* conditions: jumps when true and false; the flags in use; a text was made; there is a handler */
  u16 st[2]; u8 pass;
  char *el; u8 eset; cc *nm;
} Bc;
/* the words */
enum { T_END, T_NUM, T_STR, T_ID, T_NE = 1 + 32 * 4, T_LE, T_GE };
/* types of an expression */
enum { E_NUM = 1, E_STR = 2 };
/* what can be wrong (the texts: basc.c) */
enum { X_SYN = 1, X_NAME, X_TYPE, X_ARR, X_FUN, X_LONG, X_MEM, X_NUM, X_QUOTE, X_STAT, X_LINE, X_BLOCK, X_ARGS, X_OPEN, X_ORDER, X_DUP, X_DEEP, X_BIG, X_DIM, X_LEN, X_LAST };
#ifdef HOST
typedef unsigned long W_;
#else
typedef u16 W_;
#endif
/* the services of bascx.c. OP: an instruction with a word; PATCH: the chain x gets the value y; JMP: a jump x into the chain y, the new chain comes back;
   EXPR, NUM, STR: an expression, 0 = it was wrong; COND: b->cf = the jumps when it is false, true goes on; REF: the address of an array element -> HL;
   STORE: the value goes to a variable, an array element: its address has been pushed; SYM: a name -> b->sy (y: make it); KNOWN: a function of the language */
enum { BX_NEXT, BX_KW, BX_NEED, BX_BY, BX_WO, BX_OP, BX_PATCH, BX_JMP, BX_EXPR, BX_NUM, BX_STR, BX_COND, BX_SYM, BX_SLOT, BX_ERR, BX_REF, BX_STORE, BX_PUSH, BX_TEMP, BX_ARGS,
  BX_FLUSH, BX_LINE, BX_LVAR, BX_LINT, BX_NLIT, BX_KNOWN };
u16 bx(Bc *c, u8 k, W_ x, W_ y);
/* (bascs.c) k: 0 a line of the first pass, 1 of the second one, 2 the end of the program */
enum { BS_PRE, BS_LINE, BS_END };
void bs(Bc *c, u8 k);
void rt_get(u16 o, char *h);             /* (bascr.c) 128 bytes of the library */
/* (bascg.c) SET, the graphics, the sound. VAR: b->var = the number of the EXOS variable whose name comes, 0 = none */
enum { BG_VAR, BG_SET, BG_PLOT, BG_SOUND, BG_ENV, BG_CLEAR, BG_DISP, BG_GRAPH, BG_SCROLL };
Bc *bg(Bc *c, u8 k);
