/* tar, gunzip */
#include "sh.h"
#include "zip.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
static cc *gerr(u8 r) { return r == 1 ? "damaged data" : r ? "bad CRC" : 0; }
static u8 isgz(Str *s) { return sfill(s) > 3 && (u8)s->buf[s->pos] == 0x1F && (u8)s->buf[s->pos + 1] == 0x8B && s->buf[s->pos + 2] == 8; }
B(c_gunzip) {                           /* gunzip [-c] [-k] file ... ; zcat */
  i16 i, st = 0, h, k; u8 c = v[0][0] == 'z', keep = 0, any = 0; char *p, *t; Str *s; cc *m;
  for (i = 1; i <= n; i++) {
    if (i < n && v[i][0] == '-' && v[i][1]) { for (p = v[i] + 1; *p; p++) if (*p == 'c') c = 1; else if (*p == 'k') keep = 1; continue; }
    if (i == n) { if (any) break; s = fd[0]; c = 1; }
    else { any = 1; s = str_open(v[i], 0); if (!s) { errfs(v[0], v[i]); st = 1; continue; } }
    if (!isgz(s)) { errs(v[0], i < n ? v[i] : "stdin", "not in gzip format"); if (i < n) str_close(s); st = 1; continue; }
    if (c) m = gerr(gz(s, fd[1], -1));
    else {
      k = strlen(v[i]); t = xm(k + 5); strcpy(t, v[i]);
      if (extis(t, ".tgz")) strcpy(t + k - 4, ".tar"); else if (extis(t, ".gz")) t[k - 3] = 0; else strcat(t, ".out");
      h = zcreate(t);
      if (h < 0) { errfs(v[0], t); m = 0; st = 1; keep = 1; }
      else { m = gerr(gz(s, 0, h)); fs_close((u8)h); }
      xf(t);
    }
    if (i < n) { str_close(s); if (!m && !c && !keep) fs_unlink(v[i]); }
    if (m) { errs(v[0], i < n ? v[i] : "stdin", m); st = 1; }
  }
  return st;
}

/* ---- tar ----------------------------------------------------------- */
static u32 oct(cc *p, u8 n) { u32 v = 0; for (; n && (*p == ' ' || !*p); n--) p++; for (; n && *p >= '0' && *p < '8'; n--) v = v << 3 | *p++ - '0'; return v; }
static void puto(char *p, u32 v, u8 n) { p[n] = 0; while (n) { p[--n] = '0' + ((u8)v & 7); v >>= 3; } }
static const u16 md[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 366 };
static u32 days(u16 y, u8 m, u8 d) { return (u32)y * 365 + ((y + 1) >> 2) + md[m - 1] + (m > 2 && !((y + 2) & 3)) + d - 1; }      /* y from 1970 */
static void fromu(u32 t, u16 *time, u16 *date) {
  u32 s = t % 86400; u16 d = (u16)(t / 86400), y; u8 m;
  *time = (u16)(s / 3600) << 11 | (u16)(s % 3600 / 60) << 5 | (u16)(s % 60) >> 1;
  y = d / 366; while (days(y + 1, 1, 1) <= d) y++;
  for (m = 12; days(y, m, 1) > d; m--) ;
  d -= (u16)days(y, m, 1); *date = y < 10 ? 33 : (y - 10) << 9 | (u16)m << 5 | (d + 1);
}
static u16 csum(cc *b) { u16 i, s = 256; for (i = 0; i < 512; i++) if (i < 148 || i > 155) s += (u8)b[i]; return s; }
static u16 tget(Str *s, char *b) { u16 i, k; for (i = 0; i < 512; i += k) { k = sfill(s); if (!k) break; if (k > 512 - i) k = 512 - i; memcpy(b + i, s->buf + s->pos, k); s->pos += k; } return i; }
static void tskip(Str *s, u32 n) { while (n) { u16 k = sfill(s); if (!k) return; if (k > n) k = (u16)n; s->pos += k; n -= k; } }
static void hdr(char *b, cc *nm, Ent *e) {
  u16 d = e->date ? e->date : 33;
  memset(b, 0, 512); strcpy(b, nm); if (e->attr & A_DIR) strcat(b, "/");
  puto(b + 100, e->attr & A_DIR ? 0755 : e->attr & A_RO ? 0444 : 0644, 7); puto(b + 108, 0, 7); puto(b + 116, 0, 7);
  puto(b + 124, e->attr & A_DIR ? 0 : e->size, 11);
  puto(b + 136, days((d >> 9) + 10, (d >> 5) & 15, d & 31) * 86400 + (u32)(e->time >> 11) * 3600 + ((e->time >> 5) & 63) * 60 + (e->time & 31) * 2, 11);
  b[156] = e->attr & A_DIR ? '5' : '0'; memcpy(b + 257, "ustar", 6); b[263] = b[264] = '0';
  puto(b + 148, csum(b), 6); b[155] = ' ';
}
static i16 tadd(Str *o, char *nm, char *b, u8 vb, u8 deep) {    /* nm and everything below it */
  Ent *e = xm(sizeof(Ent)); Dir *d; Str *s; i16 st = 0; char *t; cc *p; u16 k;
  chkint();
  if (fs_stat(nm, e)) { errfs("tar", nm); xf(e); return 1; }
  for (p = nm; ; ) { if (p[0] && p[1] == ':') p += 2; else if (*p == '/') p++; else if (*p == '.' && p[1] == '/') p += 2; else break; }
  if (!*p) p = dot;
  if (!(e->attr & A_DIR) && !(s = str_open(nm, 0))) { errfs("tar", nm); xf(e); return 1; }
  if (!(e->attr & A_DIR && eq(p, dot))) { hdr(b, p, e); sputn(o, b, 512); if (vb) { outs(p); if (e->attr & A_DIR) outc('/'); nl(); con_flush(); } }
  if (!(e->attr & A_DIR)) {
    str_copy(s, o); str_close(s); k = (u16)e->size & 511;
    if (k) { memset(b, 0, 512); sputn(o, b, 512 - k); }
  } else if (deep < 10) {
    d = xm(sizeof(Dir));
    if (!fs_opendir(d, nm)) while (fs_readdir(d, e)) { if (e->name[0] == '.') continue; t = joinpath(nm, e->name); st |= tadd(o, t, b, vb, deep + 1); xf(t); }
    xf(d);
  }
  xf(e); return st;
}
B(c_tar) {
  u8 op = 0, vb = 0, big = 0, so = 0, ty, any = 0; char *f = 0, *dir = 0, *p, *b, *nm, *t; i16 i = 1, st = 0, h; Str *s, *o; u32 sz; u16 tm, dt, k; Ent *e; cc *m;
  for (; i < n && (i == 1 || v[i][0] == '-'); i++) {
    p = v[i]; if (*p == '-') p++; else if (i > 1) break;
    for (; *p; p++) {
      if (*p == 'x' || *p == 't' || *p == 'c') op = *p; else if (*p == 'v') vb = 1; else if (*p == 'z') ; else if (*p == 'O') so = 1;
      else if (*p == 'f' || *p == 'C') { t = p[1] && v[i][0] == '-' ? p + 1 : i + 1 < n ? v[++i] : 0; if (*p == 'f') f = t; else dir = t; if (t == p + 1 || p[1] == 0) break; }
      else { errs(v[0], v[i], "invalid option"); return 2; }
    }
  }
  if (!op || !f) { outln("usage: tar tf|xf|cf file.tar [-v] [-C directory] [name ...]     (.tgz too, not for c)"); return 2; }
  if (op == 'c') {
    if (i >= n) { errs(v[0], 0, "no files"); return 2; }
    o = eq(f, "-") ? fd[1] : str_open(f, 1); if (!o) { errfs(v[0], f); return 2; }
    if (dir) { nm = xm(80); fs_getcwd(nm); if (fs_chdir(dir)) { errfs(v[0], dir); xf(nm); if (o != fd[1]) str_close(o); return 2; } } else nm = 0;
    b = xm(514); b[0] = 0;
    for (; i < n; i++) { p = v[i]; k = strlen(p); if (k > 1 && p[k - 1] == '/') p[k - 1] = 0; st |= tadd(o, p, b, vb, 0); }
    memset(b, 0, 512); sputn(o, b, 512); sputn(o, b, 512);
    if (nm) fs_chdir(nm);
    if (o != fd[1]) str_close(o);
    xf(nm); xf(b);
    return st ? 2 : 0;
  }
  s = eq(f, "-") ? fd[0] : str_open(f, 0); if (!s) { errfs(v[0], f); return 2; }
  b = xm(514); b[0] = 0;
  if (isgz(s)) {
    o = str_mem(); m = gerr(gz(s, o, -1));
    if (s != fd[0]) str_close(s);
    if (m) { errs(v[0], f, m); str_close(o); return 2; }
    str_rewind(o); s = o;
  }
  nm = xm(260); t = xm(SN + 16); e = xm(sizeof(Ent)); nm[0] = 0; uniq0();
  while (tget(s, b) == 512 && b[0]) {
    chkint();
    if ((u16)oct(b + 148, 8) != csum(b)) { errs(v[0], f, any ? "damaged header" : "not a tar file"); st = 2; break; }
    any = 1; sz = oct(b + 124, 12); ty = b[156];
    if (ty == 'L') { k = sz > 250 ? 250 : (u16)sz; tget(s, b); memcpy(nm, b, k); nm[k] = 0; big = 1; tskip(s, (sz + 511 & ~511ul) - 512); continue; }
    if (ty == 'x' || ty == 'g') { tskip(s, sz + 511 & ~511ul); continue; }
    if (!big) { nm[0] = 0; b[100] = 0; if (!memcmp(b + 257, "ustar", 6) && b[345]) { memcpy(nm, b + 345, 155); nm[155] = 0; strcat(nm, "/"); } strcat(nm, b); }
    big = 0; fromu(oct(b + 136, 12), &tm, &dt);
    if (ty == 0) ty = '0'; if (ty != '0' && ty != '5' && ty != '7') sz = 0;
    if (!want(v, i, n, nm, nm)) { u8 w = 0; for (h = i; h < n; h++) if (under(nm, v[h])) w = 1; if (!w) { tskip(s, sz + 511 & ~511ul); continue; } }
    if (op == 't') {
      if (vb) { char z[12]; outs(ty == '5' ? "drwxr-xr-x " : "-rw-r--r-- "); ltoa10(sz, z); outpad(z, -9); outc(' '); stamp(dt, tm); outc(' '); }
      outln(nm); tskip(s, sz + 511 & ~511ul); continue;
    }
    short_(nm, t); if (*t && t[strlen(t) - 1] != '/' && ty == '0') uniq_(t);
    if (!*t || (ty != '0' && ty != '5' && ty != '7')) { tskip(s, sz + 511 & ~511ul); continue; }
    if (so) { u32 r = sz; if (ty != '5') while (r) { k = sfill(s); if (!k) break; if (k > r) k = (u16)r; sputn(fd[1], s->buf + s->pos, k); s->pos += k; r -= k; } if (sz & 511) tskip(s, 512 - ((u16)sz & 511)); continue; }
    p = dir ? joinpath(dir, t) : sdup(t);
    if (vb) { outln(t); con_flush(); }
    k = strlen(p) - 1;
    if (ty == '5' || p[k] == '/') { if (p[k] == '/') p[k] = 0; if (*p && fs_stat(p, e) && mkdirs(p, 1)) { errfs(v[0], p); st = 2; } }
    else {
      mkdirs(p, 0); o = str_open(p, 1);
      if (!o) { errfs(v[0], p); st = 2; tskip(s, sz); }
      else {
        u32 r = sz;
        while (r) { k = sfill(s); if (!k) { errs(v[0], f, "unexpected end"); st = 2; break; } if (k > r) k = (u16)r; sputn(o, s->buf + s->pos, k); s->pos += k; r -= k; }
        str_close(o); fs_setattr(p, A_ARC, tm, dt);
      }
      if (sz & 511) tskip(s, 512 - ((u16)sz & 511));
    }
    xf(p);
  }
  if (s != fd[0]) str_close(s);
  if (!any && !st && b[0]) { errs(v[0], f, "not a tar file"); st = 2; }
  uniq1(); xf(b); xf(nm); xf(t); xf(e);
  return st;
}
