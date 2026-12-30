/* a record of games.lst (games.c), and the data from games.dat (gdat.c, a bank of its own) */
#define GSEG 34
typedef struct { char nm[13], dir[35]; char ti[30], pu[18]; u16 yr; u8 ki, pl, ct, fl; char no[26]; } Rec;
extern u8 gs[GSEG], ng;                 /* the segments of the list, behind them those with blocks of games.dat */
enum { GD_OPEN, GD_KEEP, GD_REC, GD_CLOSE };
