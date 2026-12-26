/* small functions which mced3.c and mced4.c both have */
#define OP(o, a, p, n) me_op(o, a, p, n)
static void say(u8 d, cc *t) { strcpy(me->msg, t); me_dlg(d, 0); }
static void saye(cc *nm) {              /* the error of the last fs_ call */
  char *b = xm(66); u8 n; fs_errstr(fs_err, b); n = strlen(nm); strcpy(me->msg, n > 34 ? nm + n - 34 : nm); strcat(me->msg, ": "); b[36] = 0; strcat(me->msg, b); xf(b); me_dlg(D_ERR, 0);
}
static char *own(cc *n) { return joinpath(sdir, n); }           /* a file beside BASH.COM */
static cc fini[] = "mcedit.ini", fpos[] = "mcedit.pos", fclip[] = "mcedit.clp", fblk[] = "mcedit.blk", fmnu[] = "mcedit.mnu", fmac[] = "mcedit.mac";

