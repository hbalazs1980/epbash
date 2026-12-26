/* shared by hal.c and hal2.c */
#ifndef HOST
#define NBK 50                          /* code banks + 1 (crt.s: _banktab ...) */
extern struct { u16 a, bc, de, hl, ix; } fr;
extern char pb[130], pc[130]; extern u8 kf[48], mf[48], mg[48];
extern u8 *fiy;
u8 exos(u8 fn); u8 fish(u8 fn);
u8 seg_force(void);
#define FV(n) hal_exosvar(0, n, 0)      /* an EXDOS variable */
#define BS '\\'
extern u8 pflags; extern u32 t0;
u8 setp(cc *p, char *d); u8 er(u8 e); u8 parse(u8 whole); u8 find(void); void all(void); void flush(void); u8 look1(cc *p); u8 busy(void); u8 gone(void);
u32 now(void); void norm(char *d); void cwd_(u8 d, char *b);
char *mc_state(void); i16 run_prog(cc *path, char **v, u16 n, u8 bas); extern u8 noret, ret_st, ret_sm;
extern char glyphs[8][9];
#endif
typedef struct { u8 k[48], m[48]; u8 mode; } Fh;
