/* what is needed seldom, by parts that are always in the memory and have no room for it */
#include "sh.h"
#include "re.h"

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
  a[m] = 0; run_argv(a, m);
  for (i = n; m-- > j; ) if (a[m] != v[--i]) xf(a[m]);
  xf(x); xf(a); return 255;
}

/* Hard regular expressions, as (a*)*b: the same way is tried again and again, and the time doubles with every character. Once a search has made 4096 steps, the places
   that led to nothing are kept: the part of the pattern, the place in the line and the rounds of the groups around it. The table forgets: that only costs time.
   a 0: makes it. cnt + 128: put it down; else 1 = it is there. cnt 127: a is not a group. With \\1 in the pattern regex.c does not ask */
extern cc *rp;
typedef struct { At *a; cc *s; u8 c[4]; } Mem;
static u8 norm_(At *g, u8 n) { return g->max == 255 && n > g->min ? g->min : n; }
u8 BANKED(memo)(At *a, cc *s, Cont *k, u8 cnt) {
  Mem *m, x; u16 h, z; u8 i = 0;
  if (!a) {
    z = heap_big(); if (z < 3500) return 0;
    z = z > 9000 ? 512 : 256; rp = xm(z * sizeof(Mem) + sizeof(Mem)); memset((void *)rp, 0, z * sizeof(Mem) + sizeof(Mem)); *(u16 *)rp = z - 1; return 0;
  }
  x.c[0] = x.c[1] = x.c[2] = 0; x.c[3] = 0; x.a = a; x.s = s;
  if ((cnt & 127) == 126 && (a->max != 255 || a->min > 125)) return 0;
  if ((cnt & 127) != 127) x.c[i++] = norm_(a, cnt & 127);
  for (; k; k = k->up) if (k->grp->min > 1 || k->grp->max != 255 && k->grp->max != 1) {
    if (i > 3 || k->cnt > 126) return 0;
    x.c[i++] = norm_(k->grp, k->cnt) | (k->st == s ? 128 : 0);
  }
  h = (u16)((char *)a - (char *)0) >> 1; h += (u16)((char *)s - (char *)0) * 7 + x.c[0] * 13 + x.c[1] * 29 + x.c[2] * 53;
  m = (Mem *)rp + 1 + (h & *(u16 *)rp);
  if (cnt & 128) { *m = x; return 0; }
  return !memcmp(m, &x, sizeof(Mem));
}
