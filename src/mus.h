/* mus.c (bank 26) and ayz.c (27) */
#define NSEG 64
u8 mx_seg(u8 i);                        /* the segment i of the tune, a new one if it is needed; 0 = no memory */
u8 ay_open(u32 size, char *t);          /* the file is in the segments 0-3 */
u8 ay_tick(u8 *r);
