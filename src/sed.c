/* grep and sed */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#include "inp.h"
static void rtree(cc *dir, Vec *o) {    /* all files below a directory */
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); Vec s; u16 i; char *p;
  vec_init(&s);
  if (!fs_opendir(d, dir)) while (fs_readdir(d, e)) { p = joinpath(dir, e->name); if (e->attr & A_DIR) { char *q; q = xm(strlen(p) + 2); strcpy(q, p); strcat(q, "/"); xf(p); p = q; } vec_add(&s, p); }
  xf(d); xf(e);
  vec_sort(&s, 0);
  for (i = 0; i < s.n; i++) { p = s.v[i]; if (p[strlen(p) - 1] == '/') { p[strlen(p) - 1] = 0; rtree(p, o); xf(p); } else vec_add(o, p); }
  xf(s.v);
}
static void gpre(u8 many, u8 num, u16 ln, char k, u8 col) {
  if (many) { if (col) outs("\033[36m"); outs(fname); if (col) outs("\033[0m"); outc(k); }
  if (num) { outn(ln); outc(k); }
}
static void gline(u8 many, u8 num, u16 ln, cc *l, u8 col) { gpre(many, num, ln, '-', col); outln(l); }      /* a neighbour (-A -B -C) */
static cc gusage[] = "[-vncliqoEFhrwx] [-ABCm number] [-e] pattern | -f file [file ...]";
/* one more pattern: they are kept one in a line */
static char *gadd(char *o, cc *p) { Sb b; if (!o) return sdup(p); sb_init(&b); sb_s(&b, o); sb_c(&b, '\n'); sb_s(&b, p); xf(o); return sb_done(&b); }
/* The next line for grep. A line that does not fit in the memory (a program, a picture) comes in pieces of about 1 KB, gmore = 1: there is more of it.
   The end of a piece is the beginning of the next one, so a word at the border is found too. */
static u8 gmore; static char *gkeep;
static char *gnext(Str *s) {
  Sb b; u16 n = 0, k; char *p; cc *q; u8 z = gkeep != 0;
  if (!z) {
    n = sfill(s); if (!n) return 0;
    q = s->buf + s->pos; k = lfscan(q, n);
    if (k < n) { s->pos += k + 1; if (k && q[k - 1] == '\r') k--; p = xm(k + 1); memcpy(p, q, k); p[k] = 0; return p; }     /* (as in sgets_) */
  }
  sb_init(&b); if (z) { sb_s(&b, gkeep); xf(gkeep); gkeep = 0; }
  gmore = 0;
  while ((n = sfill(s)) != 0) {
    k = lfscan(s->buf + s->pos, n);
    if (b.n > 1000 && k + (b.n << 1) + 1500 > heap_big()) { gmore = z = 1; break; }       /* (a growing text needs its double) */
    sb_sn(&b, s->buf + s->pos, k); s->pos += k;
    if (k < n) { s->pos++; if (b.n && b.p[b.n - 1] == '\r') b.n--; break; }
  }
  if (z) for (p = b.p, k = b.n; k; k--, p++) if (!*p) *p = 1;
  k = b.n; p = sb_done(&b); if (gmore) gkeep = sdup(p + k - 80); return p;
}
B(c_grep) {
  i16 i = 1; u8 once = 0, inv = 0, num = 0, cnt = 0, lst = 0, qu = 0, fl = 0, only = 0, nofn = 0, fix = 0, rec = 0, many, wd = 0, hit, ln_x = 0; char *p, *pat = 0, *own, *l; u8 cmx, big; u16 ca = 0, cb = 0, cm = 0, lp = 0, aft = 0; Vec bf; Str *s; u16 ln, c, f; i16 st = 1; Vec fs; u8 col;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    switch (*p) {
    case 'v': inv = 1; break; case 'n': num = 1; break; case 'c': cnt = 1; break; case 'l': lst = 1; break;
    case 'q': qu = 1; break; case 'i': fl |= 2; break; case 'E': fl |= 1; break; case 'o': only = 1; break;
    case 'h': nofn = 1; break; case 'F': fix = 1; break; case 'r': case 'R': rec = 1; break; case 'w': wd = 1; break;
    case 'x': ln_x = 1; break; case 's': case 'H': break; case 'e': pat = gadd(pat, optarg_(v, n, &i, p)); p = "e"; break;
    case 'f': { char *q = optarg_(v, n, &i, p); Str *t = str_open(q, 0); if (!t) { errfs("grep", q); xf(pat); return 2; } while ((q = sgets_(t)) != 0) { pat = gadd(pat, q); xf(q); } str_close(t); if (!pat) pat = sdup("\1\2"); p = "e"; break; }
    case 'A': case 'B': case 'C': case 'm': { char o = *p; u16 k = (u16)atol_(optarg_(v, n, &i, p)); if (o == 'm') { cm = k; if (!k) return 1; } else { if (o != 'B') ca = k; if (o != 'A') cb = k; } p = "m"; break; }
    default: return usage(v, gusage);
    }
  }
  gkeep = 0; gmore = 0;                 /* (after a break the old one is gone) */
  if (*v[0] == 'e') fl |= 1; if (*v[0] == 'f') fix = 1;
  if (!pat) { if (i >= n) return usage(v, gusage); pat = v[i++]; own = 0; } else own = pat;
  { Sb b; char e = fl & 1 ? 0 : '\\'; cc *q;
    sb_init(&b);
    if (ln_x) sb_c(&b, '^'); if (wd) sb_s(&b, "\\<");
    if (ln_x || wd) { if (e) sb_c(&b, e); sb_c(&b, '('); }
    for (q = pat; *q; q++) { if (*q == '\n') { if (e) sb_c(&b, e); sb_c(&b, '|'); continue; } if (fix && strchr("\\.*[]^$", *q)) sb_c(&b, '\\'); if (fix && !e && strchr("(){}|+?", *q)) sb_c(&b, '\\'); sb_c(&b, *q); }
    if (ln_x || wd) { if (e) sb_c(&b, e); sb_c(&b, ')'); }
    if (wd) sb_s(&b, "\\>"); if (ln_x) sb_c(&b, '$');
    pat = sb_done(&b); xf(own); }
  vec_init(&fs); vec_add(&fs, sdup(v[0]));
  if (rec) { if (i >= n) rtree("", &fs); for (; i < n; i++) { Ent *e = xm(sizeof(Ent)); if (!fs_stat(v[i], e) && (e->attr & A_DIR)) rtree(v[i], &fs); else vec_add(&fs, sdup(v[i])); xf(e); } once = 1; }
  else for (; i < n; i++) vec_add(&fs, sdup(v[i]));
  many = (fs.n > 2 || rec) && !nofn; i = 1; col = tty(1);
  while ((s = nextin(fs.n, fs.v, &i, &once)) != 0) {
    ln = c = lp = aft = 0; cmx = 0; vec_init(&bf);
    if (sfill(s) && !s->buf[0]) s = bas_str(s);      /* (a BASIC program is listed) */
    if (rec && sfill(s) && !s->buf[s->pos]) { str_close(s); continue; }  /* a program */
    while ((l = gnext(s)) != 0) {
      ln++;
      hit = re_search(pat, l, 0, fl); big = gmore;
      while (gmore) {                   /* the rest of a long line */
        if (hit && re_eo[0] == strlen(l) && pat[strlen(pat) - 1] == '$') hit = 0;    /* (that was not the end of the line) */
        xf(l); if ((l = gnext(s)) == 0) break;
        if (!hit) hit = re_search(pat, l, 0, fl | 4);
      }
      hit = !cmx && hit != inv;
      if (hit) {
        st = 0; c++;
        if (qu || lst) { xf(l); xf(gkeep); gkeep = 0; break; }
        if (big && !cnt) { outs("Binary file "); outs(fname); outln(" matches"); xf(l); break; }
        if (!cnt) {
          if (cb && !only) { u16 k; if (ca | cb && lp && lp + bf.n + 1 < ln) outln("--"); for (k = 0; k < bf.n; k++) gline(many, num, ln - bf.n + k, bf.v[k], col); vec_free(&bf); vec_init(&bf); }
          else if (ca && !only && lp && lp + 1 < ln) outln("--");
          lp = ln; aft = only ? 0 : ca;
          for (f = 0; ; ) {
            if (!only) gpre(many, num, ln, ':', col); else if (inv) break;
            if (only) {
              u16 k; if (re_eo[0] > re_so[0]) { gpre(many, num, ln, ':', col); for (k = re_so[0]; k < re_eo[0]; k++) outc(l[k]); nl(); }
              f = re_eo[0]; if (re_eo[0] == re_so[0]) f++;
              do { if (f >= strlen(l) || !re_search(pat, l, f, fl)) { f = 0xFFFF; break; } f = re_eo[0] + (re_eo[0] == re_so[0]); } while (re_eo[0] == re_so[0]);
              if (f == 0xFFFF) break;
              continue;
            }
            if (col && !inv) {          /* the match in colour */
              u16 a = 0, k;
              do { if (fd[1]) sputn(fd[1], l + a, re_so[0] - a); outs("\033[31m"); for (k = re_so[0]; k < re_eo[0]; k++) outc(l[k]); outs("\033[0m"); a = re_eo[0]; } while (re_eo[0] > re_so[0] && l[a] && re_search(pat, l, a, fl | 4));
              outln(l + a);
            } else outln(l);
            break;
          }
        }
        if (cm && c >= cm) cmx = 1;
      }
      if (big) ;
      else if (!hit && aft && !cnt && !lst && !qu) { gline(many, num, ln, l, col); lp = ln; aft--; }
      else if (!hit && cb && !cmx) { vec_add(&bf, l); if (bf.n > cb) { xf(bf.v[0]); bf.n--; { u16 k; for (k = 0; k < bf.n; k++) bf.v[k] = bf.v[k + 1]; } } l = 0; }
      if (l) xf(l);
      if (cmx && !aft) break;
    }
    vec_free(&bf); str_close(s);
    if (lst && c) outln(fname);
    if (cnt) { if (many) { outs(fname); outc(':'); } outn(c); nl(); }
    if (qu && c) break;
  }
  vec_free(&fs); xf(pat);
  return st ? (fst ? 2 : 1) : 0;
}

/* ---- sed ---------------------------------------------------------- */
typedef struct Sc { struct Sc *next; char *a1, *a2; u16 n1, n2, nn, st; u8 neg, on, dn, plus, cmd, g, p, occ, fl; char *x, *y; Str *w; struct Sc *sub; } Sc;
static cc *sp; static u8 sere; static u8 squit, sdel;
static Str *sin_; static char *spat, *shold, *snext; static u16 sln; static u8 snq, snl;
static void serr(cc *m) { errs("sed", 0, m); sh_abort(1); }
static char *sdelim(char d, u8 re) {    /* up to the delimiter */
  Sb b; u8 cl = 0;
  sb_init(&b);
  for (; *sp && (*sp != d || cl); sp++) {
    if (*sp == '\\' && sp[1]) { if (sp[1] == d) { sp++; if (!re && d == '&') sb_c(&b, '\\'); sb_c(&b, *sp); continue; } sb_c(&b, *sp++); if (sp[0] == '\n') { b.p[b.n - 1] = '\\'; } }
    else if (re && *sp == '[' && !cl) cl = 1; else if (*sp == ']') cl = 0;
    sb_c(&b, *sp);
  }
  if (*sp != d) serr("unterminated command");
  sp++;
  return sb_done(&b);
}
static void saddr(char **a, u16 *k) {   /* nn: the last line of a running range */
  if (isdg((u8)*sp)) { *k = (u16)atol_(sp); while (isdg((u8)*sp)) sp++; }
  else if (*sp == '$') { *k = 0xFFFF; sp++; }
  else if (*sp == '/') { sp++; *a = sdelim('/', 1); }
  else if (*sp == '\\') { char d = *++sp; sp++; *a = sdelim(d, 1); }
}
static Sc *sparse(u8 in) {
  Sc *f = 0, **q = &f, *c; char d;
  for (;;) {
    while (isws((u8)*sp) || *sp == ';') sp++;
    if (*sp == '#') { while (*sp && *sp != '\n') sp++; continue; }
    if (!*sp) { if (in) serr("unmatched `{'"); return f; }
    if (*sp == '}') { if (!in) serr("unexpected `}'"); sp++; return f; }
    c = xm(sizeof(Sc)); memset(c, 0, sizeof(Sc)); *q = c; q = &c->next;
    if (*sp == '0' && sp[1] == ',') { c->on = 1; c->n1 = 0xFFFE; sp++; }      /* 0,/x/: x may be in the first line */
    else saddr(&c->a1, &c->n1);
    if (*sp == '~') { sp++; c->st = (u16)atol_(sp); while (isdg((u8)*sp)) sp++; if (!c->n1) c->n1 = c->st; }
    while (*sp == ' ') sp++;
    if (*sp == ',') { sp++; while (*sp == ' ') sp++; if (*sp == '+') { sp++; c->plus = 1; } saddr(&c->a2, &c->n2); if (!c->a2) { if (!c->n2 && !c->plus) serr("unexpected `,'"); c->nn = c->n2; } while (*sp == ' ') sp++; }
    while (*sp == '!') { c->neg = 1; sp++; while (*sp == ' ') sp++; }
    c->cmd = *sp; if (*sp) sp++;
    switch (c->cmd) {
    case '{': c->sub = sparse(1); break;
    case 's':
      d = *sp++; c->x = sdelim(d, 1); c->y = sdelim(d, 0); c->occ = 0; c->fl = sere;
      for (;; sp++) { if (*sp == 'g') c->g = 1; else if (*sp == 'p') c->p = 1; else if ((*sp | 32) == 'i') c->fl |= 2; else if (isdg((u8)*sp)) c->occ = c->occ * 10 + *sp - '0'; else break; }
      if (*sp == 'w') { sp++; goto wf; }
      break;
    case 'y': d = *sp++; { char *t = sdelim(d, 0); c->x = esc_text(t, 1); xf(t); t = sdelim(d, 0); c->y = esc_text(t, 1); xf(t); } if (strlen(c->x) != strlen(c->y)) serr("y: strings have different lengths"); break;
    case 'a': case 'i': case 'c': {
      Sb b; sb_init(&b);
      while (*sp == ' ') sp++;
      if (*sp == '\\') { sp++; while (*sp == ' ') sp++; if (*sp == '\n') sp++; }
      for (; *sp && *sp != '\n'; sp++) { if (*sp == '\\' && sp[1]) sp++; sb_c(&b, *sp); }
      c->x = sb_done(&b); break; }
    case 'r': case 'w': wf: {
      Sb b; sb_init(&b); while (*sp == ' ') sp++;
      for (; *sp && *sp != '\n'; sp++) sb_c(&b, *sp);
      if (c->cmd == 'r') c->x = sb_done(&b);
      else { char *t = sb_done(&b); c->w = str_open(t, 1); if (!c->w) { errfs("sed", t); sh_abort(1); } xf(t); }
      break; }
    case ':': case 'b': case 't': {
      Sb b; sb_init(&b); while (*sp == ' ') sp++;
      for (; *sp && *sp != '\n' && *sp != ';' && *sp != '}' && *sp != ' '; sp++) sb_c(&b, *sp);
      c->x = sb_done(&b); break; }
    case 'd': case 'D': case 'p': case 'P': case 'q': case 'n': case 'N': case 'h': case 'H': case 'g': case 'G': case 'x': case '=': case 'l': break;
    default: serr("unknown command");
    }
  }
}
static void sfree(Sc *c) { Sc *k; for (; c; c = k) { k = c->next; if (c->sub) sfree(c->sub); if (c->w) str_close(c->w); xf(c->a1); xf(c->a2); xf(c->x); xf(c->y); xf(c); } }
static char *slast, *stmp;                     /* // = the last expression again */
static u8 sre(char *a, u16 f, u8 fl) { if (*a) slast = a; else if (slast) a = slast; else serr("no previous regular expression"); return re_search(a, spat, f, fl); }
static u8 sone(char *a, u16 k, u16 st) { return st ? sln >= k && !((sln - k) % st) : a ? sre(a, 0, sere) : k == 0xFFFF ? snext == 0 : k == sln; }
static void slist(cc *p) {               /* l: every character visible, lines of 69 */
  static cc cs[] = "\\\\\aa\bb\ff\nn\rr\tt\vv"; char t[6]; cc *q; u8 x = 0, k;
  for (; *p; p++) {
    for (q = cs; *q && *q != *p; q += 2) ;
    if (*q) { t[0] = '\\'; t[1] = q[1]; t[2] = 0; }
    else if ((u8)*p < 32 || (u8)*p > 126) { t[0] = '\\'; t[1] = '0' + ((u8)*p >> 6); t[2] = '0' + (((u8)*p >> 3) & 7); t[3] = '0' + (*p & 7); t[4] = 0; }
    else { t[0] = *p; t[1] = 0; }
    k = strlen(t); if (x + k > 69) { outln("\\"); x = 0; }
    outs(t); x += k;
  }
  outln("$");
}
static u8 smatch(Sc *c) {
  if (!c->a1 && !c->n1) return 1;
  if (!c->a2 && !c->n2 && !c->plus) return sone(c->a1, c->n1, c->st);
  if (c->on) {
    if (c->a2 ? sone(c->a2, 0, 0) : (c->nn == 0xFFFF ? !snext : sln >= c->nn)) c->on = 0;
    return c->a2 || c->plus || sln <= c->nn;        /* (N or n may have jumped over the end: x,7 is over then, x,+2 takes this line too) */
  }
  /* a line number that N or n has jumped over begins the range too, once, if its end is not behind us */
  if (sone(c->a1, c->n1, c->st) || (!c->a1 && !c->st && !c->dn && c->n1 != 0xFFFF && sln > c->n1 && (c->a2 || c->plus || sln <= c->nn))) { c->dn = 1; if (c->plus) c->nn = c->n2 + sln; c->on = c->a2 || (c->nn == 0xFFFF ? snext != 0 : c->nn > sln); return 1; }
  return 0;
}
static char *sapp(char *a, cc *b) { char *t = xm(strlen(a) + strlen(b) + 2); strcpy(t, a); strcat(t, "\n"); strcat(t, b); xf(a); return t; }
static u8 ssubd, srest; static char *sjmp;     /* t: a substitution was made; D: once more; b, t: the label */
static void ssub(Sc *c) {
  Sb b; u16 f = 0, k, le = 0xFFFF; u8 done = 0, o = 0, q; cc *r; u8 m = 0; char ch;
  if (!sre(c->x, 0, c->fl)) return;
  sb_init(&b);
  do {
    if ((k = re_so[0]) > f) sb_sn(&b, spat + f, k - f);
    f = re_so[0];
    if (f == re_eo[0] && f == le) { if (!spat[f]) break; sb_c(&b, spat[f++]); continue; }
    o++;
    if (o < c->occ) { for (; k < re_eo[0]; k++) sb_c(&b, spat[k]); }
    else {
      done = 1; m = 0;
      for (r = c->y; *r; r++) {
        ch = *r;
        if (ch == '&' || (ch == '\\' && isdg((u8)r[1]))) {
          q = ch == '&' ? 0 : *++r - '0';
          if (re_so[q] != 0xFFFF) for (k = re_so[q]; k < re_eo[q]; k++) { ch = spat[k]; if (m & 3) ch = m & 1 ? up(ch) : lo(ch); if (m & 4) m = 0; sb_c(&b, ch); }
          continue;
        }
        if (ch == '\\' && r[1]) {
          ch = *++r;
          if (ch == 'n') ch = '\n'; else if (ch == 't') ch = '\t';
          else if (ch == 'U') { m = 1; continue; } else if (ch == 'L') { m = 2; continue; } else if (ch == 'E') { m = 0; continue; }
          else if (ch == 'u') { m = 5; continue; } else if (ch == 'l') { m = 6; continue; }
        }
        sb_c(&b, ch);
      }
    }
    m = re_eo[0] == re_so[0]; le = f = re_eo[0];
    if (m) { if (!spat[f]) break; sb_c(&b, spat[f++]); }
    if (done && !c->g) break;
  } while (sre(c->x, f, c->fl));
  sb_s(&b, spat + f);
  if (done) { ssubd = 1; xf(spat); spat = sb_done(&b); if (c->p) outln(spat); if (c->w) { sputn(c->w, spat, strlen(spat)); sputc(c->w, '\n'); } }
  else xf(b.p);
}
static i16 sargc, sargi; static char **sargv; static u8 sonce;
static char *sread(void) {
  char *l;
  for (;;) {
    if (!sin_) { sin_ = nextin(sargc, sargv, &sargi, &sonce); if (!sin_) return 0; }
    l = sgets_(sin_); if (l) return l;
    str_close(sin_); sin_ = 0;
  }
}
static char *sapnd;                     /* text for the end of the cycle */
static u8 snextl(u8 app) {              /* n, N: 0 = no more input */
  if (!snext) return 0;
  if (app) { spat = sapp(spat, snext); xf(snext); } else { xf(spat); spat = snext; }
  sln++; snext = sread();
  return 1;
}
static void srun(Sc *c) {
  char *t; Str *f; i16 k; cc *p;
  for (; c && !sdel && !squit && !sjmp; c = c->next) {
    if (smatch(c) == c->neg) continue;
    switch (c->cmd) {
    case '{': srun(c->sub); break;
    case 's': ssub(c); break;
    case 'y': for (t = spat; *t; t++) if ((p = strchr(c->x, *t)) != 0) *t = c->y[p - c->x]; break;
    case 'd': sdel = 1; break;
    case 'D': t = strchr(spat, '\n'); if (t) { t = sdup(t + 1); xf(spat); spat = t; srest = 1; } sdel = 1; break;
    case 't': if (!ssubd) break; ssubd = 0; /* fall through */
    case 'b': sjmp = c->x; break;
    case 'p': outln(spat); break;
    case 'P': for (t = spat; *t && *t != '\n'; t++) outc(*t); nl(); break;
    case 'q': squit = 1; break;
    case 'n': if (!snq) outln(spat); if (!snextl(0)) { sdel = 1; squit = 1; } break;
    case 'N': if (!snextl(1)) squit = 1; break;
    case 'h': xf(shold); shold = sdup(spat); break;
    case 'H': shold = sapp(shold, spat); break;
    case 'g': xf(spat); spat = sdup(shold); break;
    case 'G': spat = sapp(spat, shold); break;
    case 'x': t = spat; spat = shold; shold = t; break;
    case '=': outn(sln); nl(); break;
    case 'l': slist(spat); break;
    case 'i': outln(c->x); break;
    case 'c': if (!c->on || c->neg) outln(c->x); sdel = 1; break;
    case 'a': if (sapnd) sapnd = sapp(sapnd, c->x); else sapnd = sdup(c->x); break;
    case 'r': f = str_open(c->x, 0); if (f) { Sb b; sb_init(&b); while ((k = sgetc(f)) >= 0) sb_c(&b, (char)k); str_close(f); if (b.n) b.n--; t = sb_done(&b); if (sapnd) { sapnd = sapp(sapnd, t); xf(t); } else sapnd = t; } break;
    case 'w': for (p = spat; *p; p++) sputc(c->w, *p); sputc(c->w, '\n'); break;
    }
  }
}
static u8 sfrom(Sc *c, cc *lab) {       /* goes on after a label */
  for (; c; c = c->next) if ((c->cmd == ':' && eq(c->x, lab)) || (c->sub && sfrom(c->sub, lab))) { srun(c->next); return 1; }
  return 0;
}
static void sexec(Sc *prog) {
  char *l;
  srun(prog);
  while ((l = sjmp) != 0) { sjmp = 0; chkint(); if (!*l || !sfrom(prog, l)) break; }
}
B(c_sed) {
  i16 i = 1; char *p, *scr = 0; Sc *prog; u8 inpl = 0; Str *o = fd[1]; i16 last;
  snq = sere = 0; fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'n') snq = 1; else if (*p == 'r' || *p == 'E') sere = 1; else if (*p == 'i') { inpl = 1; }
    else if (*p == 'e') { char *a = optarg_(v, n, &i, p); if (scr) scr = sapp(scr, a); else scr = sdup(a); break; }
    else if (*p == 'f') { char *a = optarg_(v, n, &i, p); Str *f = str_open(a, 0); Sb b; i16 k; if (!f) { errfs("sed", a); return 1; } sb_init(&b); while ((k = sgetc(f)) >= 0) if (k != '\r') sb_c(&b, (char)k); str_close(f); scr = sb_done(&b); break; }
    else return usage(v, "[-nEi] [-e] script [file ...]");
  }
  if (!scr) { if (i >= n) return usage(v, "[-nEi] [-e] script [file ...]"); scr = sdup(v[i++]); }
  last = n; stmp = 0;
  for (;;) {
    sp = scr; prog = sparse(0);
    slast = 0; shold = sdup(""); sin_ = 0; sln = 0; squit = 0; sonce = 0; sapnd = 0;
    if (inpl) { if (i >= n) { sfree(prog); xf(shold); break; } last = i + 1; xf(stmp); stmp = xm(strlen(v[i]) + 9); strcpy(stmp, v[i]); strcpy((char *)basen(stmp), sedtmp); fd[1] = str_open(stmp, 1); if (!fd[1]) { fd[1] = o; errfs("sed", 0); return 1; } }     /* in the same directory */
    sargc = last; sargi = i; sargv = v;
    snext = sread();
    srest = 0; sjmp = 0;
    while (srest || (snext && !squit)) {
      if (!srest) { spat = snext; snext = 0; snl = lastnl; snext = sread(); if (snext) snl = 1; sln++; ssubd = 0; }
      sdel = srest = 0;
      sexec(prog);
      if (!sdel && !snq) { outs(spat); if (snl) nl(); }
      if (!srest) { xf(spat); spat = 0; }
      if (sapnd) { outln(sapnd); xf(sapnd); sapnd = 0; }
    }
    xf(snext); snext = 0; if (sin_) str_close(sin_);
    xf(shold); sfree(prog);
    if (!inpl) break;
    fs_err = 0; str_close(fd[1]); fd[1] = o;
    if (fs_err) { fs_unlink(stmp); return 4; }  /* the disk is full: the old file stays */
    if (sln) { if (fs_unlink(v[i]) || fs_rename(stmp, basen(v[i]))) { errfs("sed", v[i]); fs_unlink(stmp); fst = 4; } }
    else fs_unlink(stmp);
    i++;
  }
  xf(scr); xf(stmp);
  return fst;
}
