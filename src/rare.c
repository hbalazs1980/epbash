/* what is needed seldom, by parts that are always in the memory and have no room for it */
#include "sh.h"

/* `--`: the options end here. The commands do not know it, so it is taken out before they start: a file behind it gets ./ (-x: ./-x), the pattern of grep and sed -e.
   Commands that know it themselves (N) or take other commands (W: only when nothing but options are before it) are apart. 255: it has run, else as bi_find */
static cc nW[] = "tr\0awk\0alias\0basic\0bc\0builtin\0cal\0command\0date\0env\0epbash\0bash\0sh\0eval\0exec\0expr\0find\0help\0let\0locate\0mapfile\0read\0readarray\0ren\0seq\0sleep\0source\0.\0todo\0type\0unalias\0unset\0which\0xargs\0";
static cc nN[] = "echo\0printf\0test\0[\0set\0trap\0getopts\0declare\0export\0local\0readonly\0typeset\0:\0";
static cc nE[] = "grep\0egrep\0fgrep\0sed\0";
static u8 inl(cc *l, cc *w) { for (; *l; l += strlen(l) + 1) if (eq(l, w)) return l[0] == 't' && l[1] == 'r' && !l[2] ? 2 : 1; return 0; }
u8 BANKED(dashes)(char **v, u16 n) {
  char **a, *t, *x = 0; u16 i, j = 0, m; u8 k = inl(nN, v[0]), w = inl(nW, v[0]), e = inl(nE, v[0]), op = 0, given = 0; cc *q;
  for (i = 1; i < n && !eq(v[i], "--"); i++) {
    q = v[i];
    if (q[0] == '-' && q[1]) { if (e && (strchr(q, 'e') || strchr(q, 'f'))) { given = 1; q += strlen(q) - 1; if (*q == 'e' || *q == 'f') i++; } }
    else if (!(e && i > 1 && v[i - 1][0] == '-' && strchr("ABCm", v[i - 1][1]) && !v[i - 1][2])) op = 1;
  }
  if (i >= n || k || w && op) return bi_find(v[0]);
  a = xm((n + 1) * sizeof(char *)); m = i; memcpy(a, v, i * sizeof(char *));
  if (e && !given && !op && i + 1 < n) { a[m++] = x = sdup("-e"); a[m++] = v[++i]; }
  j = m;
  for (i++; i < n; i++) {
    t = v[i]; if (t[0] == '-' && t[1] && w != 1) { t = xm(strlen(v[i]) + 3); strcpy(t, w ? "\\" : "./"); strcat(t, v[i]); }
    a[m++] = t;
  }
  a[m] = 0; run_argv(a, m | 0x8000);
  for (i = n; m-- > j; ) if (a[m] != v[--i]) xf(a[m]);
  xf(x); xf(a); return 255;
}
