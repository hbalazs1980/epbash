/* helpers of the text tools (one copy per bank) */
static i16 usage(char **v, cc *u) { errs("usage", v[0], u); return 2; }
/* the next input: files from v[*i], or stdin once. 0 = no more */
static i16 fst; static char *fname;
static Str *nextin(i16 n, char **v, i16 *i, u8 *once) {
  Str *s;
  for (;;) {
    if (*i >= n) { if (*once) return 0; *once = 1; fname = "-"; if (!fd[0]) return 0; if (fd[0] != con) fd[0]->refs++; return fd[0]; }
    *once = 1; fname = v[(*i)++];
    if (eq(fname, "-")) { if (fd[0] != con) fd[0]->refs++; return fd[0]; }
    s = str_open(fname, 0);
    if (s) return s;
    errfs(v[0], fname); fst = 1;
  }
}
static char *optarg_(char **v, i16 n, i16 *i, char *p) { return p[1] ? p + 1 : *i + 1 < n ? v[++*i] : ""; }
