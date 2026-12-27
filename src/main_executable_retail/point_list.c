/*
 * point_list.c -- PointList_Project 8001F278 (main executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/point_list.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Projects n SVECTOR points: screen xy (SXY) -> xy[], depth -> z[]. Callers: FUN_80019690 800197B4, FUN_8002A2E4
 * 8002A30C, the shadow FUN_8002BBB8 8002BC98; stage overlays use it before SetPolyFT4 quads.
 * Fewer than six points: the PsyQ helpers (RTPT through Gte_LoadRtpt3 / Gte_StoreSxy3 / Gte_StoreSz3, then
 * RotTransPers per left-over point, whose OTZ (SZ3 / 4) is stored * 4). Six or more: inline RTPT triples with the
 * next triple's loads before the stores, then RTPS for one left-over point or RTPT with V2 = V0 for two (SZ1/SZ2).
 * Quirks kept: with n = 0 or 1 the helper path's triple loop runs until its unsigned count wraps (callers pass at
 * least 2); the inline path reads up to one triple past the end (preload).
 */
#include "gte_asm.h"

typedef short s16;
typedef int s32;
typedef unsigned int u32;

/* PsyQ libgte helpers (names Likely; their bodies are a handful of GTE transfers) */
void Gte_LoadRtpt3(const u32 *v0, const u32 *v1, const u32 *v2);   /* 80047BDC: lwc2 V0..V2, RTPT */
void Gte_StoreSxy3(u32 *a, u32 *b, u32 *c);                         /* 8004601C: swc2 SXY0..2 */
void Gte_StoreSz3(u32 *a, u32 *b, u32 *c);                          /* 80045FFC: swc2 SZ1..3 */
s32 RotTransPers(const u32 *v, u32 *sxy, s32 *p, s32 *flag);        /* 800460AC */

#define WAIT_ONE 5
#define WAIT_TWO 9

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 142 words, 92 bytes longer;
 * open: no exact form found yet. */
void PointList_Project(const u32 *p, u32 *xy, u32 *z, u32 n)
{
    if (n < 6) {
        u32 i = 0, m = n - 2;

        if (m != 0) {
            do {
                Gte_LoadRtpt3(p, p + 2, p + 4);
                p += 6;
                xy += 3;
                z += 3;
                Gte_StoreSxy3(xy - 3, xy - 2, xy - 1);
                Gte_StoreSz3(z - 3, z - 2, z - 1);
                i += 3;
            } while (i < m);
        }
        while (i < n) {
            s32 depth, flag;

            *z = RotTransPers(p, xy, &depth, &flag) << 2;
            p += 2;
            xy++;
            i++;
            z++;
        }
        return;
    }
    {
        s32 k;
        u32 w0, w1;

        gte_lwc2(0, &p[0]);
        gte_lwc2(1, &p[1]);
        gte_lwc2(2, &p[2]);
        gte_lwc2(3, &p[3]);
        gte_lwc2(4, &p[4]);
        gte_lwc2(5, &p[5]);
        k = n - 2;
        do {                                                    /* 8001F370 */
            gte_cmd(GTE_RTPT);
            p += 6;
            xy += 3;
            z += 3;
            k -= 3;
            gte_lwc2(0, &p[0]);
            gte_lwc2(1, &p[1]);
            w0 = p[4];
            w1 = p[5];
            gte_lwc2(2, &p[2]);
            gte_lwc2(3, &p[3]);
            gte_mtc2(w0, 4);
            gte_mtc2(w1, 5);
            gte_swc2(12, xy - 3);
            gte_swc2(13, xy - 2);
            gte_swc2(14, xy - 1);
            gte_swc2(17, z - 3);
            gte_swc2(18, z - 2);
            gte_swc2(19, z - 1);
        } while (k > 0);
        k += 2;
        if (k == 0)
            return;
        k -= 1;
        if (k == 0) {                                           /* one left: RTPS on the preloaded V0 */
            gte_cmd(GTE_RTPS);
            GTE_WAIT(WAIT_ONE);
            gte_swc2(14, xy);
            gte_swc2(19, z);
        } else {                                                /* two left: V2 = V0, RTPT, SXY0/1 and SZ1/2 */
            w0 = gte_mfc2(0);
            w1 = gte_mfc2(1);
            gte_mtc2(w0, 4);
            gte_mtc2(w1, 5);
            gte_cmd(GTE_RTPT);
            GTE_WAIT(WAIT_TWO);
            gte_swc2(12, xy);
            gte_swc2(13, xy + 1);
            gte_swc2(17, z);
            gte_swc2(18, z + 1);
        }
    }
}
