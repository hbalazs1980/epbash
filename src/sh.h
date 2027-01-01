/* EPBASH - a bash-like shell for the Enterprise 128 (common header) */
#ifndef SH_H
#define SH_H
#ifdef HOST
#include <stdint.h>
#include <string.h>
#include <setjmp.h>
typedef uint8_t u8; typedef uint16_t u16; typedef int16_t i16; typedef int32_t i32; typedef uint32_t u32; typedef int8_t i8;
#define BANKED(x) x
#define HEAPSZ 400000
#else
#include <string.h>
#include <setjmp.h>
typedef unsigned char u8; typedef unsigned int u16; typedef int i16; typedef long i32; typedef unsigned long u32; typedef signed char i8;
/* a function living in a code bank: defined as b_x, called through a page-0 thunk x */
#define BANKED(x) b_##x
#undef strchr                            /* the inline version of SDCC 4.2 makes wrong code */
char *schr(const char *s, u16 c);
#define strchr(s, c) schr(s, (u8)(c))
#endif
typedef const char cc;

/* ---- hal ---------------------------------------------------------- */
typedef struct { char name[13]; u8 attr; u32 size; u16 time, date; } Ent;
#define A_RO 1
#define A_HID 2
#define A_SYS 4
#define A_VOL 8
#define A_DIR 16
#define A_ARC 32
#ifdef HOST
typedef struct { void *d; char path[200]; } Dir;
#else
typedef struct { u8 kfcb[48]; u8 first; char path[66]; } Dir;
#endif
#define FE_OPEN 0x91                    /* (no code of EXDOS) the file is being written by the shell itself */
extern u8 fs_err;                       /* error code of the last fs_ call */
extern volatile u8 intr;                /* Ctrl-C / STOP seen */
i16 fs_open(cc *path, u8 mode);         /* 0 read, 1 create, 2 append, 3 scratch rw, 4 change an old file, 5 read the file (never a directory) that fs_readdir or fs_stat gave in the call just before; -1 = error */
i16 fs_read(u8 h, void *buf, u16 n);
i16 fs_write(u8 h, const void *buf, u16 n);
void fs_seek(u8 h, u32 pos);
void fs_back(u8 h, u16 n);              /* n bytes back */
u8 str_yield(void);                     /* a file gives up its big buffer (1: there was one) */
u8 fs_close(u8 h);
void fs_keep(u8 h);                     /* a file of the mode 3 is not deleted at the end */
u8 fs_opendir(Dir *d, cc *path);        /* path may end in a pattern-less dir; 0 = ok */
u8 fs_readdir(Dir *d, Ent *e);          /* 1 = got one */
u8 fs_stat(cc *path, Ent *e);           /* 0 = ok; the root is a directory too */
u8 fs_unlink(cc *path);
u8 fs_mkdir(cc *path);
u8 fs_rename(cc *from, cc *name);       /* same directory */
u8 fs_move(cc *from, cc *dir);          /* to another directory of the drive */
u8 fs_setattr(cc *path, u8 attr, u16 time, u16 date);
u8 fs_chdir(cc *path);
char *fs_abs(cc *p);                    /* the one full spelling of a path (heap) */
void fs_getcwd(char *buf);              /* buf: 80 bytes, a:/dir */
u8 fs_df(u8 drive, u32 *total, u32 *freeb);
void fs_errstr(u8 code, char *buf);     /* buf: 65 bytes */
extern u8 dwr;                          /* set by everything that changes a disk */
void ixsort(u8 seg, char *m, u16 *ix, u16 n); u8 scr_sav(u8 seg, u16 back);
#define SAVL(y, n) ((u16)(y) << 8 | (n) << 3)
u16 seg_get(void);                      /* a RAM segment (0 = none) */
u16 seg_mc(void);                       /* the same, but a code bank may have to go for it (from 256 KB up) */
void seg_put(u8 s);
void far_rd(u8 seg, u16 off, void *buf, u16 n);
void far_wr(u8 seg, u16 off, const void *buf, u16 n);
void con_write(cc *p, u16 n);
void scr_put(char *p, u8 n);            /* (scrn.c) */
void scr_out(char *p, u8 n);
u8 scr_cur(u8 on); u8 scr_roll(u8 a, u8 b, u8 up);
void scr_sync(u8 w); void fontc(u8 c, u8 *b); i16 pkey(i16 c);
i16 con_key(void);
void con_brk(void);                     /* sets intr, the keys are kept */
void bank_reset(void);
extern u8 keysw;                          /* keys waiting (after con_brk) */
i16 con_poll(void);                     /* -1 = no key */
void con_getpos(u8 *y, u8 *x);
void hal_time(u8 *t);                   /* sec min hour day month year(-1980) */
u8 hal_settime(u8 *t);
u16 hal_ticks(void);                    /* seconds since the start */
void hal_sleep(u16 fr);                 /* 1/50 s */
u8 hal_ext(cc *cmd);                    /* EXOS extension command; 0 = ok */
u8 hal_exosvar(u8 op, u8 n, u8 v);
void hal_meminfo(u8 *b);                /* 8 bytes, EXOS 20 */
void hal_exit(void);
extern cc version[];
extern cc dot[], sedtmp[];              /* literals of the core: visible from every bank */

#define HEAP0 0xC7C0u                   /* tools/link.py checks that the data ends below */
#define HEAP1 0xF000u
/* ---- heap (temporary blocks are swept after an abort) ------------- */
void heap_init(void);
void *xm(u16 n);                        /* never returns 0: aborts */
void xf(void *p);
void *xkeep(void *p);                   /* make it permanent */
void heap_sweep(void);
u16 heap_free(void); u16 heap_big(void); void heap_pack(u8 all);
u16 heap_temps(void);
char *sdup(cc *s);
char *kdup(cc *s);                      /* permanent copy */
typedef struct { char *p; u16 n, cap; } Sb;
void sb_init(Sb *b);
void sb_c(Sb *b, char c);
void sb_s(Sb *b, cc *s);
void sb_sn(Sb *b, cc *s, u16 n);
void sb_n(Sb *b, i32 v);
char *sb_done(Sb *b);
typedef struct { char **v; u16 n, cap; } Vec;
void vec_init(Vec *v);
void vec_add(Vec *v, char *s);          /* takes s */
void vec_free(Vec *v);
void vec_sort(Vec *v, u16 from);
void ltoa10(i32 v, char *buf);          /* buf: 12 */
i32 atol_(cc *s);
u8 isnum(cc *s);
u8 up(u8 c); u8 lo(u8 c);
u8 isal(u8 c); u8 isid(u8 c); u8 isws(u8 c);
#define C_SP 1                          /* classes of characters: $ ` ' " \ * ? [ */
#define C_VAL 2                         /* \ * ? [ ] */
#define C_WS 4
#define C_BAL 8                         /* what skipbal() looks at */
#define C_BR 16                         /* { ~ */
#define C_RB 32                         /* ] */
extern const u8 chtab[128];
u16 span(cc *s, u16 m);
#define isdg(c) ((u8)((c) - '0') < 10)
#define eq(a,b) (!strcmp(a,b))
char *joinpath(cc *a, cc *b);
cc *basen(cc *p);

/* ---- streams ------------------------------------------------------ */
#define S_CON 1
#define S_FILE 2
#define S_MEM 3
#define S_NUL 4
#define BUFSZ 256
typedef struct Str { struct Str *next; u8 type, refs, wr, eof; u8 h; char *buf; u16 pos, len;
  u32 rp, wp; u8 *segs; u8 nseg; i16 spill; u8 sg, rk; u16 rb, re; } Str;    /* sg: a segment for longer files (rk: used from the 3rd block on), rb, re: what is in it */
extern Str *fd[10];
extern Str *con;
extern u8 werr;
void str_init(void);
void str_seek(Str *s, u32 o);           /* a file that is read: from there */
u16 lfscan(cc *p, u16 n);               /* the characters before the LF (n: none) */
u16 eqlen(cc *a, cc *b, u16 n);         /* how many bytes are the same */
Str *str_open(cc *path, u8 mode);       /* 0 = error (fs_err) */
Str *str_mem(void);
Str *str_text(cc *s);
void str_rewind(Str *s);                /* MEM: written -> read */
void str_close(Str *s);                 /* drops a reference */
void str_flush(Str *s);
void str_abort(void);                   /* close everything but the console */
i16 sgetc(Str *s);                      /* -1 = eof */
void sputc(Str *s, char c);
void sputn(Str *s, cc *p, u16 n);
u16 sfill(Str *s);                      /* bytes ready at s->buf + s->pos, 0 = eof */
void str_copy(Str *s, Str *d);
char *sgets_(Str *s);                   /* a line without LF (heap) or 0 */
extern u8 lastnl;                       /* the last line ended in LF */
void outc(char c); void outs(cc *s); void outn(i32 v); void outln(cc *s); void nl(void);
void outpad(cc *s, i16 w);              /* w<0: right aligned */
void con_flush(void);
u8 extis(cc *p, cc *e);
void errs(cc *a, cc *b, cc *c);         /* bash: a: b: c */
void errfs(cc *a, cc *b);               /* ... with the text of fs_err */
extern u8 con_x;
extern u8 vfast;                          /* scrn.c: 0, or the high byte of the line parameter table of EXOS: 39h, 3Bh with EXOS 2.0 */
#define LPT ((u16)vfast << 8 | 0x14)     /* (segment FFh) the video address of the first line of text */
u8 tty(u8 f);

/* ---- variables ---------------------------------------------------- */
#define VF_X 1
#define VF_RO 2
#define VF_INT 4
#define VF_ARR 8
#define VF_SET 16
#define VF_ASSOC 32
#define VF_UP 64                        /* declare -u, -l */
#define VF_LOW 128
typedef struct Elem { struct Elem *next; i16 i; char *v, *k; } Elem;      /* k: the key (associative), i: then only the order */
typedef struct Var { struct Var *next; char *name; char *val; Elem *el; u8 fl; } Var;
extern Var *vars;
Var *var_find(cc *name);
Var *var_make(cc *name);                /* find or create, saved for a subshell */
cc *var_get(cc *name);                  /* 0 = unset */
cc *vgets(cc *name);                    /* "" if unset */
void var_set(cc *name, cc *val);
void var_seti(cc *name, i16 idx, cc *val);
extern u8 pst[], npst;                   /* PIPESTATUS (exec.c) */
cc *arr_get(Var *v, i16 idx);
i16 arr_ix(Var *v, char *t);            /* the index: the text t of the subscript is expanded */
extern char *arr_key;
u8 var_ro(Var *v);
void var_unset(cc *name);
void var_clear(Var *v);
void var_local(cc *name);
void scope_push(u8 sub);
void scope_pop(void);
extern u8 scope_lvl; i16 el_at(cc *name, i16 q);
i16 is_assign(cc *w);                   /* length of name part (up to = / += / [) or 0 */
void do_assign(cc *raw);
void assign_text(cc *w);                /* name=value with a ready value */

typedef struct Args { char **v; u16 n; char *name; u8 own; } Args;
extern Args pos;
void pos_free(void);

/* ---- syntax tree -------------------------------------------------- */
enum { N_CMD = 1, N_PIPE, N_AND, N_OR, N_SEQ, N_NOT, N_SUB, N_GRP, N_IF, N_WHILE, N_UNTIL, N_FOR,
  N_CFOR, N_CASE, N_ITEM, N_FUNC, N_DBR, N_ARI, N_TIME };
typedef struct Word { struct Word *next; char s[]; } Word;
enum { R_IN = 1, R_OUT, R_APP, R_HERE, R_HSTR, R_DUP, R_BOTH, R_BAPP, R_RW };
typedef struct Redir { struct Redir *next; Word *w; u8 op, fd, q; } Redir;
typedef struct Node { u8 t; u8 fl; struct Node *a, *b, *c; Word *w; Redir *r; } Node;
typedef struct Src { struct Src *up; u8 kind; cc *p; Str *st; i16 un; char *own; char *alias; u16 line, l0; } Src;     /* l0: where the command begins */
enum { SRC_STR = 1, SRC_STREAM, SRC_TTY, SRC_ALIAS };
extern Src *src;
extern u8 ps2;
void run_line_(Node *n);               /* a whole line of the prompt or of the outermost script */
Node *parse_cmd(u8 *eof);               /* one complete command line */
void node_free(Node *n);
void node_keep(Node *n);
Node *node_copy(Node *n);
Word *mkword(cc *s);
void words_free(Word *w);
void src_push(Src *s, u8 kind, cc *p, Str *st);
void src_pop(void);
char *lex_word1(void);                  /* a raw word of the current source, 0 = end */
void synerr(cc *tok);
u8 skip_line(void);
extern Args *ptop; extern u8 ptl; void pos_top(void);
#ifdef HOST
#define fs_sweep()
#else
void fs_sweep(void); void fs_sync(u8 end);
#endif

/* ---- expansion ---------------------------------------------------- */
#define X_SPLIT 1
#define X_GLOB 2
#define X_PAT 4                         /* keep the \ escapes (a pattern) */
#define X_HERE 8                        /* quotes are ordinary characters */
#define X_BRACE 16
#define X_RE 32                         /* the escapes of a regular expression (with X_PAT) */
#define X_FULL (X_SPLIT|X_GLOB|X_BRACE)
void expand(cc *raw, u8 fl, Vec *out);
char *expand1(cc *raw, u8 fl);          /* one string */
u8 match(cc *pat, cc *s);
extern u8 nocase;
u8 setmatch(cc *p, u8 c, cc **end);     /* [set] */
void glob(char *pat, Vec *out);         /* takes pat */
char *unesc(char *s);
char *cmdsub(cc *text);
char *caseconv(cc *v, u8 m);             /* ${v^} ${v^^} ${v,} ${v,,} (assign.c) */

/* ---- execution ---------------------------------------------------- */
extern i16 status;
extern u8 flow; extern i16 flown;
enum { FL_BRK = 1, FL_CONT, FL_RET, FL_EXIT };
extern u8 opt_e, opt_x, opt_u, opt_f, opt_p, interactive, noerr;
extern jmp_buf top;
void sh_abort(i16 st);                  /* ends the line of a script, or what was typed */
void sh_die(i16 st);                    /* ends everything */
Str *str_mark(void); void str_drop(Str *m);
void run_top(void);
void run_safe(char *t, u8 k);
#ifdef HOST
#define bank_set(b)
#else
void bank_set(u8 b);
#endif
void chkint(void);
i16 exec(Node *n);
i16 run_src(void);                      /* runs the current source to its end */
void exec_reset(void);
i16 run_string(cc *s);
i16 run_argv(char **v, u16 n);
i16 run_file(cc *path, char **v, u16 n, u8 child);
char *find_cmd(cc *name);
typedef struct Sub { struct Sub *up; void *tr; Args p; char *cwd; u8 e, x, u, f, p_; } Sub;
typedef struct Func { struct Func *next; char *name; Node *body; u8 refs, dead, lvl, al; } Func;      /* lvl: the subshell where it was made, al: an alias */
extern Func *funcs, *aliases;           /* alias: body = (Node*)text */
Func *func_find(Func *l, cc *name);
void alias_set(cc *name, cc *text);
void alias_del(cc *name);
typedef struct Save { struct Save *next; u8 lvl; u8 mark, osub; char *name; Var *old; } Save;     /* mark 1: a level begins, + 2: functions or aliases were changed in this subshell, old: those of the outside that are hidden meanwhile */
extern Save *saves; extern u8 sub_lvl;
void fn_new(Func *f); void fn_off(Func *f); void fn_def(Node *n); void fn_back(Save *s);     /* (fn.c, fn_def: parse.c) */
typedef i16 (*Bfn)(i16 argc, char **argv);
u8 bi_find(cc *name);                   /* (table.c) */
i16 exos_cmd(char **v, u16 n);          /* (tst.c) */
char *ex_prim(void); char *ex_word(void);  /* (expr.c, exprw.c) */
u8 dashes(char **v, u16 n);             /* (rare.c) */
u8 t_isset(char *s);                    /* (tst.c) */
u8 t_newer(u8 k, char *a, char *b);
extern Bfn bc_fn;
u8 bi_name(u8 i, char *t);
i16 leaf(u8 b, i16 n, char **v);

void mc_end(void);
#ifdef HOST
#define ret_exit()
#else
void ret_exit(void);                    /* (ret.c) */
#endif
/* ---- banks */
#define B3 3
#define B4 4
#define B5 5
#define B6 6
#define B7 7
#define B8 8
#define B9 9
#define B10 10
#define B11 11
#define B13 13
#define B14 14
#define B15 15
#define B16 16
#define B17 17
#define B18 18
#define B19 19
#define B20 20
#define B21 21
#define B22 22
#define B23 23
#define B24 24
#define B25 25
#define B26 26
#define B27 27
#define B28 28
#define B29 29
#define B30 30
#define B31 31
#define B32 32
#define B33 33
#define B34 34
#define B35 35
#define B36 36
#define B37 37
#define B38 38
#define B39 39
#define B40 40
#define B41 41
#define B42 42
#define B43 43
#define B44 44
#define B45 45
#define B46 46
#define B47 47
#define B48 48
#define B49 49
#define B50 50
#define B51 51
#define B52 52
#define B53 53
i16 copy_tree(cc *a, cc *b);
void epath(u8 first); u8 progver(cc *path, char **v, u16 n);    /* epsu.c */
u8 newdir(cc *p, u8 how);               /* help.c: the missing directory of a new file */
u8 clash(cc *a, cc *b);                 /* b is a (1) or is below a (2) */
extern u8 mc_on, re_on, awk_on;
/* trap: bit 0 EXIT, 1 INT, 2 ERR; tr_pend: Ctrl-C waits for its command */
extern u8 tr_set, tr_pend;
void trap_run(u8 k);
void *trap_in(void);                    /* a subshell begins */
void trap_out(void *s);
void trap_abort(void);
void select_(Node *n);
u8 loopend(void);
i16 copy_file(cc *a, cc *b);
i16 rm_tree(cc *a);
i16 move_file(cc *a, cc *b);
u8 viewer(Str *s, u32 size, cc *title, u8 hex); u8 viewf(cc *f, u8 hex); u8 hexed(cc *f, u32 o);      /* (view.c) hex + 64: mcview may take its place */
u8 mcview(cc *f, Str *s, u32 size, u8 fl, u32 line);     /* (mcv.c) */
u8 zip_dir(cc *f, cc *in, Ent *e); i16 zip_get(cc *f, cc *in, Vec *names, cc *to, Str *s);     /* (zip.c) */
u8 zo_open(cc *f); void zo_close(void); u8 zo_next(Str *cd, Vec *nm, u8 del, u32 at, u32 *off, u32 *len); u8 zo_copy(u8 sg, u8 h, u32 off, u32 len);
u8 dk_open(cc *f); u8 dk_next(Ent *e, char *path); u8 dk_data(i16 h, Str *s); void dk_close(void);     /* (dsk.c) */
u8 dk_rw(cc *f); u8 dk_put(char *path, i16 h, Ent *e); u8 dk_mkdir(char *path); u8 dk_del(char *path); u8 dk_free(u32 *n);
u8 isbas(Str *s); u8 bas_list(Str *s, Str *d); Str *bas_str(Str *s);     /* (bas.c) */
u8 dis_row(u8 *b, u16 pc, char *t);     /* (dasm.c) */
u8 hlang(cc *f); u8 hline(char *q, u8 *in, u8 n, u8 k, u8 st);     /* (hl.c) */
u8 game_inf(cc *nm, cc *dir, char *t);  /* (games.c) */
u8 gd(u8 op, void *r);                  /* (gdat.c) */
i16 c_pic(i16 n, char **v);
u8 fat_check(cc *name, u8 drv, i16 h);     /* (fatc.c) */
i16 asm_back(i16 n, char **v); void asm_stub(Str *o, u16 e, u16 a, char b);     /* (sync.c) */
typedef struct { u16 x, nx, y, ny, r; u8 st; } Dh; u8 df_make(cc *a, cc *b, u8 cr, Dh **o, u16 *no); u8 df_same(Str *a, Str *b, u8 *bin);     /* (diff.c) nx lines from x are ny lines from y */
u8 loc_find(cc *p, Vec *v, u16 max, u8 count);     /* (loc.c) */
u8 mx_open(cc *f, u32 size, char *t); u8 mx_tick(u8 *r); void mx_close(void);     /* (mus.c) */
u8 wav_play(cc *f, u32 size); void snd_err(cc *c, cc *f, u8 r);     /* (wav.c) */
i16 m3u(char **v, i16 n, Vec *o, u8 mix);     /* (cal.c) */
u8 acckey(u8 c, u8 old); u8 utfin(char *s); char *utfout(cc *s);     /* (drv.c) */
u8 games_state(char *t); u8 trash_put(cc *p);      /* (drv.c, trash.c) */
i16 c_man(i16 n, char **v); i16 c_diff(i16 n, char **v);
u8 tabs(char *w, char *cw, u8 cmd, Vec *v);     /* (tab.c) */
/* ---- banked services ---------------------------------------------- */
i32 arith(cc *s);                       /* s in the heap; aborts on errors */
i16 dbracket(Word *w);
void arith_reset(void);
void re_done(u8 lost);
u8 re_search(cc *pat, cc *s, u16 from, u8 fl);  /* bit0 ERE, bit1 nocase, bit2 not at bol */
extern u16 re_so[10], re_eo[10];
char *readline_(cc *prompt, u8 fl);     /* bit0 history+completion, bit1 no echo */
void hist_init(void); void hist_tail(Sb *b, u16 max);
void hist_add(cc *s);
void hist_save(void);
char *prompt_text(cc *ps);
char *esc_text(cc *s, u8 mode);         /* 1: $'..', 2: echo -e, %b (a \0 goes out at once), 0: %b into a variable */
extern u8 esc_stop;
char *fmt_printf(cc *f, char **av, i16 n, u8 out);
void date_text(cc *f, Sb *b, u16 time, u16 date);
#endif
