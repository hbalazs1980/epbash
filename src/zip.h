/* zip.c for tar.c */
u8 mkdirs(char *p, u8 self);            /* the directories of a path (self: the last one too) */
u8 short_(cc *p, char *d);              /* a name for the EXDOS, d: SN + 16 */
u8 want(char **v, i16 i, i16 n, cc *s, cc *l);
void stamp(u16 d, u16 t);
cc *under(cc *s, cc *in);
void uniq_(char *n);                    /* the same short name again: name~2 */
void uniq0(void); void uniq1(void);        /* begins, ends */
u8 gz(Str *s, Str *d, i16 h);
i16 zcreate(char *t);
#define SN 64
