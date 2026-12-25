/* shared by mc.c and mc2.c */
#define ROWS 17
#define ESZ sizeof(Fe)
typedef struct { u8 tag; Ent e; } Fe;   /* (tag first: mc_load sorts by tag and name) */
typedef struct { char path[70]; u16 n, top, cur; u16 *ix; char *mem; u8 seg, sort; u16 tags; u32 tagsz; u8 more; char at[13]; u8 zl; u16 pk; char was[70]; } Pane;   /* at: the file under the cursor when mc was left; zl: the length of the name of a ZIP in the path (0: a real directory); pk: this many files are parked: mc_park */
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
#define K_DIFF 22                       /* Ctrl-V: two files beside each other */
#define K_TREE 11                       /* Ctrl-K: the tree of the drive (tree.c) */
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
#define CARD 3
