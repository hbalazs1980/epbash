/* the heap (util.c, recov.c) */
/* block: u16 size (with header, even); bit 0 = used, bit 15 = permanent */
#ifdef HOST
typedef uint64_t hd; typedef uint32_t hs;
#define HM 16
#define PERM 0x40000000u
extern char *hbeg, *hend;
#define H(p) (*(hs *)(p))
#else
typedef u16 hs;
#define HM 2
#define PERM 0x8000u

#define hbeg ((char *)HEAP0)
#define hend ((char *)HEAP1)
#define H(p) (*(hs *)(p))
#endif
#define SZ(h) ((h) & ~(PERM | 1u))
