/* stepper.c -- the integer line stepper of two stage overlays: BAG2 Shorty's stage (stage id 5, BUST2.BIN entry 242
 * item 0) at 801DEB10, and Comet's stage (stage id 2, entry 233 item 0) at 801E220C. Both overlays load at
 * 801DB1B8. Readable representation; not built into the disc. Retail logic. The two copies have the same loop
 * instruction for instruction (one relocated jump differs) and differ only in the return test at the end. Callers:
 * Shorty 801DC444 (n = 10), 801DCDB8 (n = 60: a sprite record's position, 801DCD40), 801DEA40 (n = a speed times
 * the frame-time global 8006EE8C; returns 1 = arrived). Comet: 10 calls in a heavy frame. */

typedef short s16;
typedef int s32;

/* Shorty 801DEB10 / Comet 801E220C */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 7 of 86 words, 24 bytes shorter. */
s32 Stepper(s16 x, s16 y, s16 tx, s16 ty, s16 *out, s16 n)
{
    s16 dx = tx - x, dy = ty - y;
    s16 sx = 1, sy = 1;
    s16 err = 0;
    s32 k = 0;                  /* iterations run; retail keeps (k + 1) << 16 in t1 */

    if (dx < 0) { sx = -1; dx = -dx; }      /* (s16): -32768 stays -32768 */
    if (dy < 0) { sy = -1; dy = -dy; }

    if (n > 0) {
        do {
            if (dx < dy) {                  /* y is the major axis: dy + 1 steps at most */
                if (!(dy < k)) {
                    y += sy;
                    err += dx;
                    if (!(err < dy)) { x += sx; err -= dy; }
                }
            } else {                        /* x major (also dx == dy) */
                if (!(dx < k)) {
                    x += sx;
                    err += dy;
                    if (!(err < dx)) { y += sy; err -= dx; }
                }
            }
            k++;
        } while (k < n);
    }
    out[0] = x;                 /* sh at +0 and +4: the x and z of a 32-bit vector */
    out[2] = y;
#ifdef COMET
    return k >= dy && k >= dx;  /* Comet 801E2340: both distances covered */
#else
    return k >= dy || k >= dx;  /* Shorty 801DEC3C: either distance covered */
#endif
}
