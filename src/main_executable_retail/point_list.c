/*
 * point_list.c -- PointList_Project 8001F278 (main executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/point_list.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Projects n SVECTOR points: screen xy (SXY) -> xy[], depth -> z[]. Callers: Sparks_Draw 800197B4, FUN_8002A2E4
 * 8002A30C, the shadow FUN_8002BBB8 8002BC98; stage overlays use it before SetPolyFT4 quads.
 * Fewer than six points: the PsyQ helpers (RTPT through RotTransPers3_nom / ReadSXSYfifo / ReadSZfifo3, then
 * RotTransPers per left-over point, whose OTZ (SZ3 / 4) is stored * 4). Six or more: inline RTPT triples with the
 * next triple's loads before the stores, then RTPS for one left-over point or RTPT with V2 = V0 for two (SZ1/SZ2).
 * Quirks kept: with n = 0 or 1 the helper path's triple loop runs until its unsigned count wraps (callers pass at
 * least 2); the inline path reads up to one triple past the end (preload).
 */
typedef short s16;
typedef int s32;
typedef unsigned int u32;

/* PsyQ libgte helpers (names Likely; their bodies are a handful of GTE transfers) */
void RotTransPers3_nom(const u32 *v0, const u32 *v1, const u32 *v2);   /* 80047BDC: lwc2 V0..V2, RTPT */
void ReadSXSYfifo(u32 *a, u32 *b, u32 *c);                         /* 8004601C: swc2 SXY0..2 */
void ReadSZfifo3(u32 *a, u32 *b, u32 *c);                          /* 80045FFC: swc2 SZ1..3 */
s32 RotTransPers(const u32 *v, u32 *sxy, s32 *p, s32 *flag);        /* 800460AC */

void PointList_Project(const u32 *p, u32 *xy, u32 *z, u32 n)
{
    if (n < 6) {
        u32 i;

        for (i = 0; i < n - 2; i += 3) {
            RotTransPers3_nom(p, p + 2, p + 4);
            p += 6;
            xy += 3;
            z += 3;
            ReadSXSYfifo(xy - 3, xy - 2, xy - 1);
            ReadSZfifo3(z - 3, z - 2, z - 1);
        }
        while (i < n) {
            s32 depth, flag;

            *z = RotTransPers(p, xy, &depth, &flag) << 2;
            p += 2;
            xy++;
            i++;
            z++;
        }
    } else {
        /* %0 = p, %1 = xy, %2 = z, %3 = the points left */
        __asm__ volatile(
            ".set\tnoreorder\n\t"
            ".set\tnoat\n\t"
            "lwc2  $0, 0(%0)\n\t"
            "lwc2  $1, 4(%0)\n\t"
            "lwc2  $2, 8(%0)\n\t"
            "lwc2  $3, 12(%0)\n\t"
            "lwc2  $4, 16(%0)\n\t"
            "lwc2  $5, 20(%0)\n\t"
            "addiu %3, %3, -2\n\t"
            "1:\n"
            ".word 0x4A280030\n\t"             /* RTPT */
            "addiu %0, %0, 24\n\t"
            "addiu %1, %1, 12\n\t"
            "addiu %2, %2, 12\n\t"
            "addiu %3, %3, -3\n\t"
            "lwc2  $0, 0(%0)\n\t"              /* the next three points while the GTE works */
            "lwc2  $1, 4(%0)\n\t"
            "lw    $8, 16(%0)\n\t"
            "lw    $9, 20(%0)\n\t"
            "lwc2  $2, 8(%0)\n\t"
            "lwc2  $3, 12(%0)\n\t"
            "mtc2  $8, $4\n\t"
            "mtc2  $9, $5\n\t"
            "swc2  $12, -12(%1)\n\t"           /* this triple's results */
            "swc2  $13, -8(%1)\n\t"
            "swc2  $14, -4(%1)\n\t"
            "swc2  $17, -12(%2)\n\t"
            "swc2  $18, -8(%2)\n\t"
            "swc2  $19, -4(%2)\n\t"
            "bgtz  %3, 1b\n\t"
            "nop\n\t"
            "addiu %3, %3, 2\n\t"
            "beq   %3, $0, 9f\n\t"             /* none left */
            "addiu %3, %3, -1\n\t"
            "bne   %3, $0, 3f\n\t"
            "nop\n\t"
            ".word 0x4A180001\n\t"             /* one left: RTPS */
            "li    $1, 5\n\t"
            "2:\n"
            "bne   $1, $0, 2b\n\t"
            "addiu $1, $1, -1\n\t"
            "nop\n\t"
            "swc2  $14, 0(%1)\n\t"
            "swc2  $19, 0(%2)\n\t"
            "j     9f\n\t"
            "nop\n\t"
            "3:\n"
            "mfc2  $8, $0\n\t"                 /* two left: V2 = V0, RTPT */
            "mfc2  $9, $1\n\t"
            "mtc2  $8, $4\n\t"
            "mtc2  $9, $5\n\t"
            ".word 0x4A280030\n\t"
            "li    $1, 9\n\t"
            "4:\n"
            "bne   $1, $0, 4b\n\t"
            "addiu $1, $1, -1\n\t"
            "nop\n\t"
            "swc2  $12, 0(%1)\n\t"
            "swc2  $13, 4(%1)\n\t"
            "swc2  $17, 0(%2)\n\t"
            "swc2  $18, 4(%2)\n\t"
            "9:\n"
            ".set\tat\n\t"
            ".set\treorder\n\t"
            :: "r"(p), "r"(xy), "r"(z), "r"(n) : "$1", "$8", "$9", "memory");
    }
}
