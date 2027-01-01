/*
 * pose_blend.c -- Pose_BlendMatrix 80012140 with its helpers Pose_LerpRow 800120CC (assembly in retail) and
 * Pose_NormalizeRow 800122E0 (inside its own block of assembly), and Clip_RootOffset 800128CC (main executable).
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


/* NONMATCHING: Pose_LerpRow is assembly in retail: no compiler fills t0..t2 first. */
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

/* 800122E0 Pose_NormalizeRow: a routine of the assembly block below, with its vector in t0..t2, called three times. It
 * multiplies v by 1 / |v|. |v|^2 comes from the GTE (SQR, the low 16 bits of each part), the GTE's leading-zero count
 * (made even) gives the exponent, and the top bits of |v|^2 index a table of 1 / sqrt in 4.12:
 *     lz = clz(sq) & ~1;  n = lz < 24 ? sq >> (24 - lz) : sq << (lz - 24);
 *     v = v * table[n - 0x40] >> ((31 - lz) >> 1);                                                                 */

/* 80012140 Pose_BlendMatrix: C around one block of assembly, which holds Pose_NormalizeRow too (800122E0..800123A4). Rows 1
 * and 2 are mixed; x = row 2 x row 1 and z = row 1 x x make the three axes square again, then each is brought to
 * length 1. A matrix marked "no pose" is left alone. */
#define NO_POSE ((s32)0x80000000)
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct { s16 row0[3], row1[3], row2[3]; } Scratch;

void Pose_BlendMatrix(const MATRIX *a, const MATRIX *b, MATRIX *out, s32 t, s32 count)
{
    Scratch *s = SCRATCH;
    s32 u = 0x1000 - t;
    s32 i;

    for (i = 0; i < count; i++) {
        if (a->t[0] != NO_POSE) {
            Pose_LerpRow(a->m[1], b->m[1], t, u, s->row1);
            Pose_LerpRow(a->m[2], b->m[2], t, u, s->row2);
            __asm__ volatile(
                ".set\tnoreorder\n\t"
                ".set\tnoat\n\t"
                "lh    $8, 6(%0)\n\t"               /* t0..t2 = row 1 = y, t3..t5 = row 2 */
                "lh    $9, 8(%0)\n\t"
                "lh    $10, 10(%0)\n\t"
                "lh    $11, 12(%0)\n\t"
                "lh    $12, 14(%0)\n\t"
                "lh    $13, 16(%0)\n\t"
                "cfc2  $2, $0\n\t"                  /* OP reads the rotation matrix's diagonal: keep the caller's */
                "cfc2  $3, $2\n\t"
                "cfc2  $6, $4\n\t"
                "ctc2  $8, $0\n\t"
                "ctc2  $9, $2\n\t"
                "ctc2  $10, $4\n\t"
                "mtc2  $13, $11\n\t"
                "mtc2  $11, $9\n\t"
                "mtc2  $12, $10\n\t"
                "nop\n\t"
                ".word 0x4B78000C\n\t"              /* OP sf 1: x = row 2 x y >> 12 */
                "li    $1, 1\n\t"
                "1:\n"
                "bne   $1, $0, 1b\n\t"
                "addiu $1, $1, -1\n\t"
                "mfc2  $15, $25\n\t"
                "mfc2  $24, $26\n\t"
                "mfc2  $25, $27\n\t"
                "ctc2  $15, $0\n\t"
                "ctc2  $24, $2\n\t"
                "ctc2  $25, $4\n\t"
                "mtc2  $10, $11\n\t"
                "mtc2  $8, $9\n\t"
                "mtc2  $9, $10\n\t"
                "nop\n\t"
                ".word 0x4B78000C\n\t"              /* z = y x x >> 12 */
                "mtc2  $15, $0\n\t"                 /* x waits in V0 and V1 */
                "mtc2  $24, $1\n\t"
                "mtc2  $25, $2\n\t"
                "nop\n\t"
                "nop\n\t"
                "mfc2  $11, $25\n\t"
                "mfc2  $12, $26\n\t"
                "mfc2  $13, $27\n\t"
                "ctc2  $2, $0\n\t"
                "ctc2  $3, $2\n\t"
                "ctc2  $6, $4\n\t"
                "jal   2f\n\t"                      /* row 1 = y at length 1 */
                "nop\n\t"
                "sh    $8, 6(%1)\n\t"
                "sh    $9, 8(%1)\n\t"
                "sh    $10, 10(%1)\n\t"
                "move  $8, $11\n\t"
                "move  $9, $12\n\t"
                "jal   2f\n\t"                      /* row 2 = z at length 1 */
                "move  $10, $13\n\t"
                "sh    $8, 12(%1)\n\t"
                "sh    $9, 14(%1)\n\t"
                "sh    $10, 16(%1)\n\t"
                "mfc2  $8, $0\n\t"
                "mfc2  $9, $1\n\t"
                "mfc2  $10, $2\n\t"
                "jal   2f\n\t"                      /* row 0 = x at length 1 */
                "nop\n\t"
                "sh    $8, 0(%1)\n\t"
                "sh    $9, 2(%1)\n\t"
                "j     5f\n\t"
                "sh    $10, 4(%1)\n\t"
                "2:\n"                              /* 800122E0: brings t0..t2 to length 1 */
                "mtc2  $8, $9\n\t"
                "mtc2  $9, $10\n\t"
                "mtc2  $10, $11\n\t"
                ".word 0x4AA00428\n\t"              /* SQR sf 0 */
                "nop\n\t"
                "nop\n\t"
                "nop\n\t"
                "nop\n\t"
                "mfc2  $15, $25\n\t"
                "mfc2  $24, $26\n\t"
                "mfc2  $25, $27\n\t"
                "addu  $15, $15, $24\n\t"
                "addu  $2, $15, $25\n\t"            /* v0 = the squared length */
                "mtc2  $2, $30\n\t"
                "li    $14, 31\n\t"
                "nop\n\t"
                "mfc2  $3, $31\n\t"                 /* v1 = its leading zeros, made even */
                "li    $1, -2\n\t"
                "and   $3, $3, $1\n\t"
                "subu  $14, $14, $3\n\t"
                "addiu $15, $3, -24\n\t"            /* its top seven bits or so pick the table entry */
                "bltz  $15, 3f\n\t"
                "sra   $14, $14, 1\n\t"             /* t6 = half the exponent */
                "j     4f\n\t"
                "sllv  $24, $2, $15\n\t"
                "3:\n"
                "li    $15, 24\n\t"
                "subu  $15, $15, $3\n\t"
                "srav  $24, $2, $15\n\t"
                "4:\n"
                "addiu $24, $24, -64\n\t"
                "sll   $24, $24, 1\n\t"
                "lui   $1, 0x8001\n\t"
                "addu  $1, $1, $24\n\t"
                "lh    $25, 0($1)\n\t"              /* 1 / sqrt */
                "mtc2  $8, $9\n\t"
                "mtc2  $25, $8\n\t"
                "mtc2  $9, $10\n\t"
                "mtc2  $10, $11\n\t"
                ".word 0x4B90003D\n\t"              /* GPF sf 0 */
                "nop\n\t"
                "nop\n\t"
                "nop\n\t"
                "nop\n\t"
                "mfc2  $8, $25\n\t"
                "mfc2  $9, $26\n\t"
                "mfc2  $10, $27\n\t"
                "srav  $8, $8, $14\n\t"
                "srav  $9, $9, $14\n\t"
                "jr    $31\n\t"
                "srav  $10, $10, $14\n\t"
                "5:\n"
                ".set\tat\n\t"
                ".set\treorder\n\t"
                :: "r"(s), "r"(out)
                : "$1", "$2", "$3", "$6", "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "$31", "memory");
        }
        a++;
        b++;
        out++;
    }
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
