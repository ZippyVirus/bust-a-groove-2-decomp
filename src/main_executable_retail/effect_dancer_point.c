/*
 * effect_dancer_point.c -- 8002EFFC Effect_DancerPoint (Main Executable; name Speculative, from its callers
 * Effect_StartCounterRing 80018D70 and 80018DD8).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/effect_dancer_point.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * On stage kind 11 (the Robo stage) an effect point is given in a dancer's frame: rotate it by the dancer's root
 * matrix (model + 0x14C4) and add the matrix's translation; on every other stage it is copied unchanged.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { short m[3][3]; int t[3]; } MATRIX;     /* PsyQ MATRIX: t at +0x14 */
SVECTOR *ApplyMatrixSV(MATRIX *m, const void *v, SVECTOR *r); /* 80045D7C PsyQ LIBGTE (GTE) */

extern u8 *g_StageObject;             /* 8008A2C8 Likely */
extern u8 *g_DancerObjects[2][2];     /* 80060E30 Confirmed: {actor, companion} per side (8-byte stride) */

void Effect_DancerPoint(const u32 *point, SVECTOR *out, int side)
{
    u8 kind = g_StageObject[0];
    if (kind == 11) {
        MATRIX *m = (MATRIX *)(g_DancerObjects[side][0] + 0x14C4);
        ApplyMatrixSV(m, point, out);
        out->vx += m->t[0];
        out->vy += m->t[1];
        out->vz += m->t[2];
    } else {
        ((u32 *)out)[0] = point[0];
        ((u32 *)out)[1] = point[1];
    }
}
