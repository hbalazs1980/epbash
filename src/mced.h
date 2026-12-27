/* mcedit: what mced.c (the text), mceds.c (the screen, the keys), mced2.c (dialogs, menus) and mced3.c, mced4.c (files, search, the longer functions) share */
#define NSG 4                           /* the segments of a text, */
#define TAIL 0x100                      /* (the end of the last one is not used: every place fits in 16 bits), */
#define MAXT 65000u
#define NUS 3                           /* and of its undo log */
#define NBM 100                         /* bookmarks */
#define NWIN 8
#define NMAC 16
#define TBUF 512
typedef struct {
  u8 sg[NSG], ns; u16 size, gs, gl;     /* the text: gs bytes, a gap of gl bytes, the rest */
  u16 cu, ls, tp; u16 cl, tl, nl, cc, want, left;     /* the cursor, its line, the top of the screen; as lines; LFs in the text; the column, the wished one; the first column shown */
  u16 m1, m2; u8 mk; u16 mc1, mc2;      /* the block: mk 0 none, 1 it grows with the cursor, 2 fixed; + 4 columns */
  u16 f1, f2;                           /* what was found */
  u8 dr_, lr_, shm_, mod, ovw, lb, lang;        /* dr: what must be drawn: 0 nothing, 1 the line of the cursor, 2 the lines da..db, 3 everything; lr: the last key went to the side,
                                           the column is a new wish; shm: the block was begun with SHIFT and an arrow; lb: the line ends of the file: 0 LF, 1 CR LF, 2 CR */
  u8 us[NUS], nu, ug, nolog, um[11]; u16 up, ue, uc;  /* (from here on: not needed for reading) the log: the place, the end (redo), the cursor and the block (uc, um) there; ug: the group of the last key */
  char name[70]; u8 nb; u16 bm[NBM];
} Win;
typedef struct {                        /* the options, as they are in the file */
  u8 wrap, half, bstab, fill, tabsp, autoi, conf, savp, vtr, vtab, syn, after, pers, beyond, group, wlen, smode, nums, scase, sback, ssel, sword, stype; char bext[4];
} Opt;
#define WH0 22                          /* lines of text on the screen */
typedef struct {                        /* what the text on the screen was drawn from; row() needs nothing else */
  u16 a, b, c1, c2, f1, f2, left, size, nl; u8 col, nb, lang, op[5];   /* the block (from, to, columns), what was found, the options */
} Pic;
typedef struct Me {
  Opt o; char pat[64], rep[64], in[76];     /* in: what was typed in a dialog */
  Win w;                                /* a copy of the window for the other banks, me_op and me_x make it */
  Win *wl[NWIN]; u8 nw, aw;             /* the files that are not on the screen */
  char ob[128], cell[84]; u8 ink[84];
  u8 buf[TBUF], tb[TBUF];               /* buf: gap and log; tb: everything else */
  u8 ss; u8 rec, mac[64], nmac, play; char msg[76];     /* ss: a segment for the picture below a dialog */
  u16 rv, rc; u8 quit, redr, kl, lowb_; u16 rs[23], da, db, stl, bk; u8 lbn, arow; jmp_buf keep; u16 bs0; Str *f0[3]; struct Me *up; Str *em; u8 cell2[84]; u16 so[20]; u16 bs, be;     /* em: where the error messages of commands go */
  u8 nj, ji; char *jv[9]; u8 nm, mk_[NMAC], *mp[NMAC], reps;     /* the places of ESC -, the macros */
  u8 sd, spl, ssl, sin; Src *sz; Args sp, *spt; Sub *ssub;          /* the shell before a command was run */
  Pic pc, pn; u8 todo[WH0]; u16 lo_, sf;                 /* since the text was drawn: its first lo_ and its last sf bytes are the same */
} Me;
extern Me *me;
/* the functions of mced.c for the others */
enum { O_RD, O_BOL, O_EOL, O_LINEAT, O_NTH, O_INS, O_DEL, O_INSR, O_PUT, O_STRIP, O_BLK, O_GOTO, O_LINE, O_CENT, O_KEY, O_NEW, O_FREE, O_LOADSEG, O_SET, O_SWITCH, O_CMD, O_MOVE, O_NOFND, O_MARK, O_REM };
u16 me_op(u8 op, u16 a, u8 *p, u16 n);
/* mceds.c: the screen, the loop of the keys, columns */
enum { S_LOOP, S_DRAW, S_COPY, S_COLDEL, S_COLGET, S_COLPUT, S_BRACK, S_REFR };
u16 me_scr(u8 s, u16 a);
u16 me_y(u8 c, u16 a);                  /* mced4.c: search, replace, declarations, paragraphs, macros, options */
/* the dialogs of mced2.c */
enum { D_SEARCH, D_REPL, D_CONF, D_GOTO, D_QUIT, D_SAVEAS, D_SAVE, D_BLK, D_INSF, D_LOAD, D_SORT, D_EXT, D_GEN, D_SMODE, D_LIT, D_MSG, D_ERR, D_MACRO, D_DELM, D_REPT, D_BIG, D_EXIST, D_ABOUT, D_HELP, D_MENU, D_PICK, D_WLIST, D_OPEN, D_SHUT, D_UNDER, D_PLAN };
u16 me_dlg(u8 d, void *p);
u8 me_x(u8 c, u16 a);                   /* mced3.c: a command. 1: the text is to be drawn */
/* the commands. The first ones are done by mced.c */
enum { C_NONE, C_UP, C_DOWN, C_LEFT, C_RIGHT, C_WLEFT, C_WRIGHT, C_PGUP, C_PGDN, C_HOME, C_END, C_TOP, C_BOT, C_SUP, C_SDN, C_TSCR, C_BSCR,
  C_ENTER, C_BS, C_DEL, C_TAB, C_DELL, C_DELE, C_DELW, C_DELWB, C_UNDO, C_REDO, C_INS, C_MARK, C_CMARK, C_MALL, C_UNMARK, C_COPY, C_MOVE, C_REMOVE, C_BRACK, C_NUMS, C_SYN, C_BM, C_BMN, C_BMP, C_BMF, C_REFR, C_CHAR, C_ESC, C_SCREEN, C_NEXT, C_PREV, C_LIT,
  C_X, C_HELP = C_X, C_MENU, C_SAVE, C_SAVEAS, C_OPEN, C_NEW, C_CLOSE, C_HIST, C_INSF, C_BLK, C_ABOUT, C_QUIT, C_CCOPY, C_CCUT, C_CPASTE, C_FIND, C_AGAIN, C_REPL, C_RAGAIN, C_GOTO, C_DECL, C_DBACK, C_DFWD, C_MACRO, C_DELM, C_REPT, C_DATE, C_PARA, C_SORT,
  C_EXT, C_COMPL, C_UMENU, C_WLIST, C_GEN, C_SMODE, C_LANG, C_MNUF, C_SETUP, C_TWRAP, C_LOAD, C_START, C_PLAY, C_FREE, C_NOMEM, C_LOADF, C_OPTS };
