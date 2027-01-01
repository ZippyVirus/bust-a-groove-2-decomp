/*
 * pose_blend.c -- Pose_BlendMatrix 80012140 with its helpers Pose_LerpRow 800120CC and Pose_NormalizeRow 800122E0
 * (hand-written GTE assembly in retail), and Clip_RootOffset 800128CC (main executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/pose_blend.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Pose_BlendMatrix blends `count` rotation matrices between two poses: rows 1 and 2 are interpolated, re-
 * orthogonalised with two cross products and every row normalised. Every frame blends both dancers' keyframes (60
 * joints in a Comet match); a clip change adds a crossfade (up to 122), which makes those frames the heavy ones
 *.
 */
#include "gte_asm.h"

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;      /* PsyQ; t[0] == 0x80000000 marks "no pose" */

#define SCRATCH ((s16 *)0x1F800000)
#define RSQRT_TABLE ((const u8 *)0x80010000)    /* 1/sqrt in 4.12 by the top bits of a squared length (s16 entries,
                                                 * indexed from 0x40: an index below reads under the table) */

/* NONMATCHING: Pose_LerpRow and Pose_NormalizeRow are hand-written assembly in retail (no C compiler fills t0..t2 in this
 * order, and Pose_NormalizeRow takes its vector in them). Pose_NormalizeRow is only proven inside Pose_BlendMatrix. Retail
 * keeps the two in one block: Pose_BlendMatrix calls 800122E0..800123A4, which stands in front of its own end 800123A4..800123E8. So the
 * ledger counts the whole block, 80012140..800123E8, as Pose_BlendMatrix. */
/* 800120CC Pose_LerpRow: out = (a * t >> 12 << 12 + b * u) >> 12 on the GTE (GPF sf=1, then GPL sf=1), stored as three
 * halfwords. Fifth argument on the stack. */
void Pose_LerpRow(const s16 *a, const s16 *b, s32 t, s32 u, s16 *out)
{
    s32 x = a[0], y = a[1], z = a[2];

    gte_mtc2(t, 8);
    gte_mtc2(x, 9);
    gte_mtc2(y, 10);
    gte_mtc2(z, 11);
    gte_cmd(GTE_GPF12);
    x = b[0];
    y = b[1];
    z = b[2];
    gte_mtc2(u, 8);
    gte_mtc2(x, 9);
    gte_mtc2(y, 10);
    gte_mtc2(z, 11);
    gte_cmd(GTE_GPL12);
    x = gte_mfc2(25);
    y = gte_mfc2(26);
    z = gte_mfc2(27);
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

/* 800122E0 Pose_NormalizeRow (in and out in t0..t2 in retail): v * rsqrt(|v|^2) with the table's precision. The
 * squares are of the low 16 bits (IR, SQR sf=0 lm=1, MAC saturation not modelled); LZCS/LZCR give the leading bits;
 * the table index is the top 7 bits; GPF sf=0 with IR0 = the table entry, then >> the half exponent. */
static void Pose_NormalizeRow(s32 v[3])
{
    u32 sq, lz;
    s32 shift, k, n, r;

    gte_mtc2(v[0], 9);
    gte_mtc2(v[1], 10);
    gte_mtc2(v[2], 11);
    gte_cmd(GTE_SQR0_LM);
    sq = gte_mfc2(25);
    sq += gte_mfc2(26);
    sq += gte_mfc2(27);
    gte_mtc2(sq, 30);
    lz = gte_mfc2(31) & ~1u;
    shift = (s32)(0x1F - lz) >> 1;
    k = lz - 0x18;
    n = k < 0 ? (s32)sq >> ((0x18 - lz) & 31) : (s32)(sq << (k & 31));
    r = *(const s16 *)(RSQRT_TABLE + ((n - 0x40) << 1));
    gte_mtc2(v[0], 9);
    gte_mtc2(r, 8);
    gte_mtc2(v[1], 10);
    gte_mtc2(v[2], 11);
    gte_cmd(GTE_GPF0);
    v[0] = (s32)gte_mfc2(25) >> (shift & 31);
    v[1] = (s32)gte_mfc2(26) >> (shift & 31);
    v[2] = (s32)gte_mfc2(27) >> (shift & 31);
}

#define WAIT_BLEND 1

/* 80012140 Pose_BlendMatrix (frame 0x40; count is the fifth argument). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 172 words, 8 bytes longer;
 * open: no exact form found yet. */
void Pose_BlendMatrix(const MATRIX *a, const MATRIX *b, MATRIX *out, s32 t, s32 count)
{
    s32 u = 0x1000 - t;

    if (count <= 0)
        return;
    do {
        if (a->t[0] != (s32)0x80000000) {
            s32 r1[3], x[3], z[3];
            u32 d0, d2, d4;

            Pose_LerpRow(a->m[1], b->m[1], t, u, &SCRATCH[3]);          /* 1F800006 */
            Pose_LerpRow(a->m[2], b->m[2], t, u, &SCRATCH[6]);          /* 1F80000C */
            {
                s32 r20, r21, r22;

                r1[0] = SCRATCH[3];
                r1[1] = SCRATCH[4];
                r1[2] = SCRATCH[5];
                r20 = SCRATCH[6];
                r21 = SCRATCH[7];
                r22 = SCRATCH[8];
                /* OP sf=1 with the rotation diagonal set to row 1 (the caller's R11R12/R22R23/R33 words saved and
                 * restored): x = r2 x r1 >> 12 */
                d0 = gte_cfc2(0);
                d2 = gte_cfc2(2);
                d4 = gte_cfc2(4);
                gte_ctc2(r1[0], 0);
                gte_ctc2(r1[1], 2);
                gte_ctc2(r1[2], 4);
                gte_mtc2(r22, 11);
                gte_mtc2(r20, 9);
                gte_mtc2(r21, 10);
                gte_cmd(GTE_OP12);
                GTE_WAIT(WAIT_BLEND);
            }
            x[0] = gte_mfc2(25);
            x[1] = gte_mfc2(26);
            x[2] = gte_mfc2(27);
            /* then z = r1 x x >> 12, with x parked in the GTE's V0/V1 meanwhile (VXY0 = x[0], VZ0 = x[1], VXY1 = x[2]) */
            gte_ctc2(x[0], 0);
            gte_ctc2(x[1], 2);
            gte_ctc2(x[2], 4);
            gte_mtc2(r1[2], 11);
            gte_mtc2(r1[0], 9);
            gte_mtc2(r1[1], 10);
            gte_cmd(GTE_OP12);
            gte_mtc2(x[0], 0);
            gte_mtc2(x[1], 1);
            gte_mtc2(x[2], 2);
            z[0] = gte_mfc2(25);
            z[1] = gte_mfc2(26);
            z[2] = gte_mfc2(27);
            gte_ctc2(d0, 0);
            gte_ctc2(d2, 2);
            gte_ctc2(d4, 4);
            Pose_NormalizeRow(r1);
            out->m[1][0] = r1[0];
            out->m[1][1] = r1[1];
            out->m[1][2] = r1[2];
            Pose_NormalizeRow(z);
            out->m[2][0] = z[0];
            out->m[2][1] = z[1];
            out->m[2][2] = z[2];
            /* x read back from the V registers: VXY0 and VXY1 return the whole words, VZ0 its low half sign-extended */
            x[0] = gte_mfc2(0);
            x[1] = gte_mfc2(1);
            x[2] = gte_mfc2(2);
            Pose_NormalizeRow(x);
            out->m[0][0] = x[0];
            out->m[0][1] = x[1];
            out->m[0][2] = x[2];
        }
        a++;
        b++;
        out++;
    } while (--count != 0);
}

/* ------------------------------------------------------------------------------------------------------------
 * 800128CC Clip_RootOffset (name Likely; called by Camera_StartResultShot 800155B8/80015600 and
 * Actor_RebaseRootOnClipChange 8002A820). Samples the actor's current clip root (Clip_SampleRoot 800126B8 into the
 * actor's +0x830 block) at `frame`, the length rounded up to a multiple of the clip's key step (clip byte 6, when it
 * is 2 or more), and returns the root offset halved: out = actor's s16 +0xC1C/+0xC1E/+0xC20 >> 1. On BAG2's stage 11
 * (the rooftops) a dancer whose +7 is 0 (a human, not the giant) gets it divided by 8 more: the tiny dancers.
 * Retail quirks: the unreachable divide-by-zero trap (byte 6 >= 2 there); the >> 3 is written (v << 16) >> 0x13 of the
 * halved 16-bit value (== v >> 3); v0 is left as scratch (callers ignore it). */
extern u8 *g_StageObject;                                   /* 8008A2C8 */
void Clip_SampleRoot(u8 *block, u32 frame, s32 arg, u32 length);   /* 800126B8 */



void Clip_RootOffset(u8 *actor, unsigned frame_, s32 arg, s32 *out, u32 length)
{
    u16 frame = frame_;
    u8 *clip = (*(u8 ***)(actor + 0x824))[*(s32 *)(actor + 0x154C)];
    u32 step = clip[6];
    s16 x, y, z;

    if (step >= 2)
        Clip_SampleRoot(actor + 0x830, frame, arg, (length + step - 1) / step * step);
    else
        Clip_SampleRoot(actor + 0x830, frame, arg, length);
    x = *(s16 *)(actor + 0xC1C) >> 1;
    out[0] = x;
    y = *(s16 *)(actor + 0xC1E) >> 1;
    out[1] = y;
    z = *(s16 *)(actor + 0xC20) >> 1;
    out[2] = z;
    if (g_StageObject[0] == 11 && actor[7] == 0) {
        out[0] = x >> 3;
        out[1] = y >> 3;
        out[2] = z >> 3;
    }
}
