/* games, F7: the picture of a game: NAME.PIC or NAME.SCR next to the program, or in the directory pics next to BASH.COM */
#include "sh.h"
#ifndef HOST
#include "mc.h"
i16 c_pic(i16 n, char **v);
static char *look(cc *dir, cc *nm) {    /* dir + nm (up to its dot) + .pic or .scr, or 0 */
  char *t = xm(strlen(dir) + 20), *p; Ent *e = xm(sizeof(Ent)); u8 r;
  strcpy(t, dir); p = t + strlen(t); if (p > t && p[-1] != '/') *p++ = '/';
  while (*nm && *nm != '.') *p++ = *nm++;
  strcpy(p, ".pic"); r = fs_stat(t, e);
  if (r) { strcpy(p, ".scr"); r = fs_stat(t, e); }
  if (!r && e->attr & A_DIR) r = 1;
  xf(e); if (!r) return t;
  xf(t); return 0;
}
static char *find1(cc *dir, cc *nm) {
  char *d, *r = look(dir, nm);
  if (!r) { d = joinpath(sdir, "pics"); r = look(d, nm); xf(d); }
  return r;
}
/* shows it until a key is pressed. 1: there is none (nm, or the name of its directory) */
u8 BANKED(gpic)(cc *dir, cc *nm) {
  char *t = find1(dir, nm), *a[2], b[4];
  if (!t && dir[3]) t = find1(dir, basen(dir));
  if (!t) return 1;
  strcpy(b, "pic"); a[0] = b; a[1] = t; c_pic(2, a); xf(t);
  return 0;
}
#endif
