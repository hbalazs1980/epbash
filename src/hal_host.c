/* hal for tests on Linux */
#include "sh.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <time.h>
u8 fs_err; volatile u8 intr; cc version[] = "EPBASH host";
static int fds[64]; static char *names[64];
i16 fs_open(cc *p, u8 m) {
  int f = open(p, m == 0 || m == 5 ? O_RDONLY : m == 1 ? O_WRONLY | O_CREAT | O_TRUNC : m == 4 ? O_RDWR : m == 2 ? O_WRONLY | O_CREAT | O_APPEND : O_RDWR | O_CREAT | O_TRUNC, 0644), i;
  struct stat st;
  if (f >= 0 && !fstat(f, &st) && S_ISDIR(st.st_mode)) { close(f); errno = EISDIR; f = -1; }
  if (f < 0) { fs_err = errno; return -1; }
  for (i = 0; i < 64; i++) if (!fds[i]) { fds[i] = f + 1; names[i] = m == 3 ? strdup(p) : 0; return i; }
  return -1;
}
i16 fs_read(u8 h, void *b, u16 n) { int r = read(fds[h] - 1, b, n); if (r < 0) fs_err = errno; return r; }
i16 fs_write(u8 h, const void *b, u16 n) { int r = write(fds[h] - 1, b, n); if (r < 0) fs_err = errno; return r; }
void fs_seek(u8 h, u32 p) { lseek(fds[h] - 1, p, SEEK_SET); }
u8 fs_close(u8 h) { close(fds[h] - 1); fds[h] = 0; if (names[h]) { unlink(names[h]); free(names[h]); names[h] = 0; } return 0; }
void fs_keep(u8 h) { free(names[h]); names[h] = 0; }
u8 fs_opendir(Dir *d, cc *p) { d->d = opendir(*p ? p : "."); strcpy(d->path, *p ? p : "."); if (!d->d) { fs_err = errno; return 1; } return 0; }
static void ent(struct stat *s, Ent *e) {
  struct tm *t = localtime(&s->st_mtime);
  e->attr = S_ISDIR(s->st_mode) ? A_DIR : s->st_mode & 0200 ? A_ARC : A_RO | A_ARC; e->size = S_ISDIR(s->st_mode) ? 0 : s->st_size;
  e->time = t->tm_hour << 11 | t->tm_min << 5 | t->tm_sec >> 1; e->date = (t->tm_year - 80) << 9 | (t->tm_mon + 1) << 5 | t->tm_mday;
}
u8 fs_readdir(Dir *d, Ent *e) {
  struct dirent *x; struct stat s; char b[500];
  while ((x = readdir(d->d))) { if (!strcmp(x->d_name, ".") || !strcmp(x->d_name, "..")) continue; if (strlen(x->d_name) > 12) continue;
    snprintf(b, 500, "%s/%s", d->path, x->d_name); if (stat(b, &s)) continue; strcpy(e->name, x->d_name); ent(&s, e); return 1; }
  closedir(d->d); return 0;
}
u8 fs_stat(cc *p, Ent *e) { struct stat s; if (stat(p, &s)) { fs_err = errno; return 1; } ent(&s, e); strncpy(e->name, basen(p), 12); e->name[12] = 0; return 0; }
#define R(x) if (x) { fs_err = errno; return 1; } return 0
u8 fs_unlink(cc *p) { R(remove(p)); }
u8 fs_mkdir(cc *p) { R(mkdir(p, 0755)); }
u8 fs_rename(cc *a, cc *b) { char t[300]; strcpy(t, a); strcpy(t + (basen(a) - a), b); R(rename(a, t)); }
u8 fs_move(cc *a, cc *d) { char t[300]; sprintf(t, "%s/%s", *d ? d : ".", basen(a)); R(rename(a, t)); }
u8 fs_setattr(cc *p, u8 a, u16 t, u16 d) { (void)p; (void)a; (void)t; (void)d; return 0; }
u8 fs_chdir(cc *p) { R(chdir(p)); }
char *fs_abs(cc *p) {
  char t[1000], r[1000], *o = r, *q; if (*p == '/') *t = 0; else { getcwd(t, 400); strcat(t, "/"); } strcat(t, p);
  for (q = strtok(t, "/"); q; q = strtok(0, "/")) { if (!strcmp(q, ".")) continue; if (!strcmp(q, "..")) { while (o > r && *--o != '/') ; continue; } o += sprintf(o, "/%s", q); }
  if (o == r) *o++ = '/'; *o = 0; return sdup(r);
}
void fs_getcwd(char *b) { char t[400]; getcwd(t, 400); strncpy(b, t, 79); b[79] = 0; }
u8 fs_df(u8 d, u32 *t, u32 *f) { *t = 737280; *f = 100000; return 0; }
void fs_errstr(u8 c, char *b) { strncpy(b, strerror(c), 64); }
static char seg[200][16384]; static u8 su[200]; int maxseg = 100;
u16 seg_get(void) { int i; for (i = 1; i < maxseg; i++) if (!su[i]) { su[i] = 1; return i; } return 0; }
u16 seg_mc(void) { return seg_get(); }
u8 seg_force(void) { return (u8)seg_get(); }
u8 *host_seg(u8 s) { return (u8 *)seg[s]; }
void seg_put(u8 s) { su[s] = 0; }
void far_rd(u8 s, u16 o, void *b, u16 n) { memcpy(b, seg[s] + o, n); }
void far_wr(u8 s, u16 o, const void *b, u16 n) { memcpy(seg[s] + o, b, n); }
void con_write(cc *p, u16 n) { write(1, p, n); }
i16 con_key(void) { char c; return read(0, &c, 1) == 1 ? (u8)c : 4; }
i16 con_poll(void) { return -1; }
void con_getpos(u8 *y, u8 *x) { *y = 0; *x = 0; }
void hal_time(u8 *t) { time_t x = time(0); struct tm *m = localtime(&x); t[0] = m->tm_sec; t[1] = m->tm_min; t[2] = m->tm_hour; t[3] = m->tm_mday; t[4] = m->tm_mon + 1; t[5] = m->tm_year - 80; }
u8 hal_settime(u8 *t) { (void)t; return 0; }
u16 hal_ticks(void) { static time_t s; if (!s) s = time(0); return time(0) - s; }
void hal_sleep(u16 f) { usleep(f * 20000); }
u8 hal_ext(cc *c) { (void)c; return 1; }
u8 hal_exosvar(u8 o, u8 n, u8 v) { (void)o; (void)n; (void)v; return rand(); }
void hal_meminfo(u8 *b) { memset(b, 5, 8); }
void hal_exit(void) { exit(status); }
char *readline_(cc *p, u8 fl) { static char b[1000]; if (p) fputs(p, stdout); fflush(stdout); if (!fgets(b, 1000, stdin)) return 0; b[strcspn(b, "\n")] = 0; (void)fl; return sdup(b); }
void hist_init(void) {} void hist_add(cc *s) { (void)s; } void hist_save(void) {}
i16 c_history(i16 n, char **v) { (void)n; (void)v; return 0; }
i16 c_mc(i16 n, char **v) { (void)n; (void)v; return 0; }
i16 c_mced(i16 n, char **v) { (void)n; (void)v; return 0; }
i16 c_edit(i16 n, char **v) { (void)n; (void)v; return 0; }
void scr_sync(u8 w) { (void)w; }
void con_brk(void) {}
