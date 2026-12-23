/* awk: the program tree, shared by the parser (awkp.c) and the interpreter (awk.c) */
#include "sh.h"
typedef struct { i32 m; i16 e; } Num;   /* m * 10^e; a whole number has e = 0 while it fits */
/* a value or a variable; T_IN: text from the input, a number if it looks like one; T_REF: s = the caller's Val */
enum { T_UN, T_NUM, T_STR, T_IN, T_ARR, T_REF };
typedef struct { u8 t; Num n; char *s; } Val;
typedef struct Ent { struct Ent *h, *d; Val v; u8 dead; char k[]; } Ent_;       /* h: next in the bucket, d: next in time */
typedef struct { Ent_ *b[16]; Ent_ *first, *last; u8 loop, dead; } Arr;
typedef struct Sym { struct Sym *next; Val v; char name[]; } Sym;
typedef struct N { u8 op, x; struct N *a, *b, *c, *d; } N;      /* d: the next one of a list */
typedef struct Fun { struct Fun *next; N *par, *body; u8 n, def; char name[]; } Fun;
enum { O_NUM = 1, O_STR, O_RE, O_VAR, O_LOC, O_FLD, O_IDX, O_ASG, O_COND, O_OR, O_AND, O_IN, O_MAT, O_REL, O_CAT, O_BIN,
  O_NEG, O_POS, O_NOT, O_PRE, O_POST, O_CALL, O_BI, O_GETL, O_LST,
  S_EXPR, S_PRINT, S_PRINTF, S_IF, S_WHILE, S_DO, S_FOR, S_FORIN, S_BLK, S_NEXT, S_EXIT, S_RET, S_BRK, S_CONT, S_DEL,
  R_BEGIN, R_END, R_PAT, R_RNG };
/* the comparisons (x of O_REL) */
enum { C_LT, C_LE, C_EQ, C_NE, C_GT, C_GE };
/* the functions (x of O_BI), in the order of the table in awkp.c */
enum { F_LENGTH, F_SUBSTR, F_INDEX, F_SPLIT, F_SUB, F_GSUB, F_MATCH, F_SPRINTF, F_TOLOWER, F_TOUPPER, F_INT, F_SQRT, F_RAND, F_SRAND,
  F_SYSTEM, F_CLOSE, F_FFLUSH, F_EXP, F_LOG, F_SIN, F_COS, F_ATAN2 };
extern N *ak_rules; extern Sym *ak_syms, *ak_nf;
u8 ak_parse(cc *text);                  /* 0 = ok */
void ak_free(u8 lost);                     /* the tree */
void ak_num(cc **s, Num *r);            /* the number at *s */
Sym *ak_sym(cc *name);                  /* find or create */
/* what the two halves of the interpreter (awk.c, awkn.c: a bank each) use of each other */
/* inside its own bank a function is called directly */
#if defined(AWK_1) && !defined(HOST)
#define IN1(x) b_##x
#else
#define IN1(x) x
#endif
#if defined(AWK_2) && !defined(HOST)
#define IN2(x) b_##x
#else
#define IN2(x) x
#endif
#define eval IN1(ak_eval)
#define vfree IN1(ak_vfree)
#define afind IN1(ak_afind)
#define find IN1(ak_find)
#define store IN1(ak_store)
#define join IN1(ak_join)
#define arr IN1(ak_arr)
#define cell IN1(ak_cell)
#define aclear IN1(ak_aclear)
#define pieces IN1(ak_pieces)
#define oclose IN1(ak_oclose)
#define str_ IN2(ak_str)
#define symstr IN2(ak_sstr)
#define looks IN2(ak_looks)
#define toi IN2(ak_toi)
#define arith_ IN2(ak_arith)
#define cmp IN2(ak_cmp)
#define bi IN2(ak_bi)
#define fmtv IN2(ak_fmtv)
#define rec ak_rec
#define seed ak_seed
#define oseed ak_oseed
#define nr ak_nr
#define s_fs ak_fs
#define s_cfmt ak_cfmt
#define s_rst ak_rst
#define s_rl ak_rl
extern Sym *s_fs, *s_cfmt, *s_rst, *s_rl; extern char *rec; extern i32 nr, seed, oseed;
void ak_die(void);
void eval(N *n, Val *r);                /* r becomes a value of its own */
void vfree(Val *v);
Ent_ *afind(Arr *a, cc *k, u8 make);
u8 find(cc *pat, cc *s, u16 from);      /* re_so[0], re_eo[0] */
void store(N *n, Val *v);               /* v goes into the variable, element or field n (v stays) */
void join(void);                        /* $0 is up to date */
Arr *arr(N *n); Val *cell(N *n);
void aclear(Arr *a);
void pieces(char *s, cc *fs, Arr *a);   /* the pieces of s become the fields or the elements of a */
extern u16 ak_spn;
i16 oclose(cc *name);                   /* 0: all */
char *str_(Val *v, Sym *f);             /* the text of a value; the value keeps it */
char *symstr(Sym *s);
u8 looks(cc *s, Num *r);                /* a number, with blanks around it; r: its value or that of the beginning */
i32 toi(Val *v);                        /* takes v */
void arith_(u8 op, Num *a, Num *b);     /* a = a op b */
i8 cmp(Val *a, Val *b);
void bi(u8 f, N *l, Val *r);
char *fmtv(cc *f, N *l, Num *one);      /* the values: l, or one number */
