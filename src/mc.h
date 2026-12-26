/* shared by mc.c and mc2.c */
extern u8 mcop, mcmb, mcro;                   /* mc.ini: 1 no menu bar, 2 the hidden files are not shown, 4 no waiting for a key after a command; the lines of the menu bar; of the list */
#define ROWS mcro                       /* (17 - mcmb. Not an expression: SDCC 4.6.0 makes a - (17 - b) + 1 wrong) */
#define CLM 120                         /* the line of the commands */
#define ESZ sizeof(Fe)
typedef struct { u8 tag; Ent e; } Fe;   /* (tag first: mc_load sorts by tag and name) */
typedef struct { char path[70]; u16 n, top, cur; u16 *ix; char *mem; u8 seg, sort; u16 tags; u32 tagsz; u8 more; char at[13]; u8 zl; u16 pk; char was[70], flt[16], last[70], back[70]; u8 pz; } Pane;  /* pz: a list of files from anywhere (mcx.c), so many with the .. */    /* at: the file under the cursor when mc was left; zl: the length of the name of a ZIP in the path (0: a real directory); flt: only these files; last, back: this directory and the one before; pk: this many files are parked: mc_park */
extern Pane *pn; extern u8 act;         /* the two panels, the active one */
extern u8 ed_on; extern char *sdir;
/* the frame borrows these characters (restored at the end) */
#define B_V '|'
#define B_H 127
#define B_TL '{'
#define B_TR '}'
#define B_BL '`'
#define B_BR '\\'
#define B_L '['
#define B_R ']'
#define K_FIND 6                        /* the keys of the new functions: Ctrl-F, D, L, S */
#define K_CMP 4
#define K_DRV 12
#define K_QS 19
#define K_ZIP 26
#define K_LOC 23                        /* Ctrl-W: find on the whole card */
#define K_TREE 11                       /* Ctrl-K: the tree of the drive (tree.c) */
/* keys that only mc gives itself: the menus, ESC (= ALT) and Ctrl-X sequences (mcw.c) */
enum { MK_DIFF = 0xC0, MK_OUT, MK_HOT, MK_CD, MK_HIST, MK_PREV, MK_NEXT, MK_INFO, MK_CHMOD, MK_TAGS, MK_PATH, MK_OPATH, MK_HID, MK_LAY, MK_TOP, MK_MID, MK_BOT, MK_ODIR, MK_SORT, MK_FILT, MK_DSIZE, MK_NAME, MK_COLOR, MK_NEWF,
  MK_PAUSE, MK_BACK, MK_HOTADD, MK_PGUP, MK_SAME, MK_EXT, MK_MNU, MK_LINE, MK_FILEL, MK_MKD, MK_VIEW, MK_FCOL, MK_COLF, MK_EXTP, MK_OWN = 0x40 };       /* MK_OWN + 0-19: a line of the menu F2 (mc3.c), only from the menus */
enum { A_NONE, A_DRAW, A_LOAD, A_LOADP, A_OTHER, A_RUN, A_RUNQ, A_CD, A_LINE, A_MOVE, A_LIST, A_EDIT, A_DSK, A_UNZ, A_COPIED };    /* what mc.c does after mc_each and mc_do */
#define K_RUN 1                         /* mc_menu: run mcmd */
extern char mc_ob[120];                /* a piece of output */
u8 kb_row(u8 v);                        /* (crt.s) */
extern Fe f1, f2;
void mc_put(Pane *p, u16 k, Fe *e); void mc_drop(Pane *p); u8 mc_load(Pane *p, cc *at_); void mc_park(Pane *p); u8 mc_back(Pane *p, u8 lost); u8 mc_kinds(Str *s); u8 mc_alt(void); void mc_scr(u8 open);
extern u8 mcsame;                       /* mc_load: the other panel has just read the same directory */
void mc_help(void); u8 mc_drv(void); char *mc_edit(cc *nm); void mc_zipcmd(char *nm); char *mc_zipnm(void); char *mc_tar(cc *nm, u8 f3); u8 mc_ren(char *pat);
i16 mc_pick(cc *title, Vec *v, u8 hot); u8 mc_dsk(u8 what); u8 mc_ask(cc *title, cc *a); u8 mc_menu(void); u8 mc_diff(void); extern char *mcmd;
char *mc_find(u8 whole); u8 mc_input(cc *title, cc *a, char *b, u8 max);
u16 mc_cmp(u8 full);
void mc_qv(void); extern u8 qv;         /* the quick view (qv.c): 0 off, 1 it is right, 2 to be drawn */
#define K_QV 17                         /* Ctrl-Q */
char *mc_tree(void); extern u8 mckey; void mc_pal(void); void mc_theme(void); extern u8 *mcpal;     /* (tree.c) */
u8 gpic(cc *dir, cc *nm);                /* (gpic.c) */
extern u8 dk[27]; extern char (*dn)[12]; void drives(void); u8 curd(void);       /* (drv.c, for games.c) */
u8 mc_each(u8 what); u8 mc_do(u8 c); u8 mc_led(i16 c); u8 mc_pfx(i16 c, u8 x); void mc_bar(u8 s); u16 mc_pull(void); void mc_say(cc *a, u8 k); char *mc_inf(void);        /* mcw.c */
extern char *mccl; extern u8 mccn, mccp; extern u16 mcmv;      /* the line of the commands: text, length, cursor; A_MOVE */
void mc_save(void); void mc_rest(u8 keep); void mc_undlg(void);         /* mc.c: the picture before a dialog, and back */
u8 mc_own(u8 k); void mc_ini(void); char *hist_get(u16 back);  /* mc3.c, tree.c, ed.c */
extern u8 *mccol; void mc_vl(u8 k); void mc_cols(void); void mc_lpal(void); u8 mc_lset(u8 k, u8 r, u8 i); u8 mc_fcol(u8 k, u8 r, Fe *e); u8 mc_pzin(Pane *p, u16 i); char *mc_pnm(Pane *p, u16 i, cc *nm); u8 mc_pzv(Pane *p, Vec *v); u16 mc_pzl(Pane *p); extern u8 mcpzi; u8 mc_extp(void); u8 mc_vs(void); void mc_vt(u8 k); char *mc_view(cc *nm);     /* mcx.c, mc3.c */
extern u8 qvi;                          /* the quick view shows information (C-x i) */
#define CARD 3
