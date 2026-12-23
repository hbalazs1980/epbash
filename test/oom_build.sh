mkdir -p /tmp/lk/src; cp /root/w/bash/src/* /tmp/lk/src; cd /tmp/lk/src;  sed -i 's/\(define HEAPSZ\).*/\1 57344/' sh.h
python3 - <<'P'
s=open('util.c').read()
s=s.replace("""void *xm(u16 n) {
  char *p, *q; hs s, need; u8 pass;""","""#include <stdlib.h>
#include <stdio.h>
extern u8 ron, lon;
int failat=-2;
static void hchk(void){ char *p=hbeg; while(p<hend){ if(!SZ(H(p))||SZ(H(p))>60000){fprintf(stderr,"HEAPBAD\\n");abort();} p+=SZ(H(p)); } if(p!=hend){fprintf(stderr,"HEAPBAD\\n");abort();} }
void *xm(u16 n) {
  char *p, *q; hs s, need; u8 pass;
  if (failat==-2) { char *e=getenv("FAILAT"); failat = e?atoi(e):-1; }
  if (failat>0 && ron) { if(!--failat) { hchk(); xm_fail(); } }""",1)
s=s.replace("""  if (!p) return;
  p = (char *)p - HM;""","""  if (!p) return;
  p = (char *)p - HM;
  if (!(H(p)&1)) { fprintf(stderr,"DOUBLEFREE\\n"); abort(); }
  memset((char*)p+HM, 0xDD, SZ(H(p))-HM);""",1)
open('util.c','w').write(s)
P
gcc -DHOST -g -O1 -w -fsanitize=address,undefined -fno-sanitize-recover=undefined -funsigned-char -o ../hf *.c
