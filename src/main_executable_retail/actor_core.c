/*
 * actor_core.c -- small actor, camera and model-node routines of the Main Executable.
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/actor_core.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 *   80013E50 Camera_InitMatch        Likely    (Game Flow Match_Prepare / VsMatch_LoadScene / Practice_LoadScene)
 *   80019AE0 Actor_StartEffect       Confirmed (Game Flow Match_UpdateFrame)
 *   80027A80 Actor_GetAnimStatus     Likely    (Game Flow)
 *   800126B8 Clip_SeekFrame          Likely    (new name; pose_blend.c calls it Clip_SampleRoot)
 *   (80013430, the node matrix composer, is Object_BuildMatrices in pose_tree.c.)
 *   8001EEF8 RotMatrixZYX            Confirmed (new name; the executable's own RotMatrix: Rz * Ry * Rx)
 *   80029D84 ModelNode_DrawIfInFront Likely    (new name)
 *   80035CFC Vec_ScaleToShort        Likely    (hit_effects.c's name, Speculative there; the body is decompiled here)
 *   8002B63C Side_SetBaseMatrix      Likely    (new name)
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;
typedef signed char    s8;

typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;          /* PsyQ, 0x20 bytes (m 18 + pad 2, t at +0x14) */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

/* ==== 80013E50 Camera_InitMatch (Likely) ==============================================================================
 * Before a dance: resets the match camera director. Default eye (0, 0x1F5, 0xA6A) and look (0, 0x1F5, 0), the shot
 * and owner state, then the camera's own resets (80014584, 80017F18, 80018560, 80018088). The first camera path: on
 * game type 4 (the ending / result scene) on stage kind 0 the result path 80016BA8 with the "path running" word
 * 8005E4CC set to 1 during the call; otherwise 80014300 with the stage's first path (**(stage + 0xA4)), -0x400 and the
 * default path record 80052020. Then 8005E4CC is cleared and the camera seed 80018060 (an empty routine in BAG2) gets
 * Random() * GetRCnt(RCntCNT2). Callee names are neutral (not decompiled here). */
extern s32 g_CamEye[3];             /* 8005E4F0 */
extern s32 g_CamLook[3];            /* 8005E550 */
extern s32 g_CamWordE4C0;           /* 8005E4C0 */
extern u8  g_CamByteE4C4;           /* 8005E4C4 */
extern s16 g_CamHalfE548;           /* 8005E548 */
extern s16 g_GameType;              /* 8005E6A4 */
extern u8 *g_StageObject;           /* 8008A2C8 */
extern s32 g_CamPathRunning;        /* 8005E4CC */
extern s32 g_CamWordE3C0;           /* 8005E3C0 */
extern s8  g_CamShotSide;           /* 8005E427 */
extern s32 g_CamWordE4C8;           /* 8005E4C8 */
extern u8  g_CamByteE419;           /* 8005E419 */
extern u8  g_CamByteE418;           /* 8005E418 */
extern s32 g_CamShotTimerA;         /* 8005E41C */
extern s32 g_CamShotTimerB;         /* 8005E420 */
extern s16 g_CamHalfE424;           /* 8005E424 */
extern u8  g_CamAttackOwner;        /* 8005E525 */
extern u8  g_CamByteE44C;           /* 8005E44C */
extern u8  g_CamByteE426;           /* 8005E426 */
extern s16 g_CamHalfE49C;           /* 8005E49C */
extern s32 g_CamPathDefault[];      /* 80052020 */

void Camera_ResetDirector(void);                            /* 80014584 */
void Camera_StartResultPath(void);                          /* 80016BA8 */
void Camera_StartPath(s32 path, s32 time, s32 *record);     /* 80014300 */
s32  Random(void);                                          /* 80018068 (BIOS rand) */
u32  GetRCnt(u32 spec);                                     /* 8004B828 PsyQ LIBAPI */
void Camera_Seed(s32 seed);                                 /* 80018060: jr ra / nop in BAG2 */
void Camera_ResetShake(void);                               /* 80017F18 */
void Camera_ResetFade(void);                                /* 80018560 */
void Camera_ResetFlash(void);                               /* 80018088 */

void Camera_InitMatch(void)
{
    s32 r;

    g_CamEye[0] = 0;
    g_CamEye[1] = 0x1F5;
    g_CamEye[2] = 0xA6A;
    g_CamLook[0] = 0;
    g_CamLook[1] = 0x1F5;
    g_CamLook[2] = 0;
    g_CamWordE4C0 = 0;
    g_CamByteE4C4 = 0;
    g_CamHalfE548 = 0;
    Camera_ResetDirector();
    if (g_GameType == 4 && g_StageObject[0] == 0) {
        g_CamPathRunning = 1;
        Camera_StartResultPath();
    } else {
        Camera_StartPath(**(s32 **)(g_StageObject + 0xA4), -0x400, g_CamPathDefault);
    }
    g_CamWordE3C0 = 0;
    g_CamShotSide = -1;
    g_CamWordE4C8 = 0;
    g_CamByteE419 = 0;
    g_CamByteE418 = 0;
    g_CamShotTimerA = 0;
    g_CamShotTimerB = 0;
    g_CamHalfE424 = 0;
        g_CamByteE44C = 0;
g_CamAttackOwner = 0;
    g_CamPathRunning = 0;
    g_CamByteE426 = 0;
    g_CamHalfE49C = 0x100;
    r = Random();
    Camera_Seed(r * (s32)GetRCnt(0xF2000002));
    Camera_ResetShake();
    Camera_ResetFade();
    Camera_ResetFlash();
}

/* ==== 80019AE0 Actor_StartEffect (Confirmed) ==========================================================================
 * Stores the effect id at actor + 0x1724 and starts it: (s16)(id - 1) < 21 through the jump table 80010198. Ids 4..9
 * and 20 have no handler (store only); 2 / 3 set the variant byte +0x1722 to 0 / 7; 19 also clears the side's byte
 * 8005E670[actor + 5]. Callers: Game Flow Match_UpdateFrame (Jammer reactions, streak bursts 0x0F..0x13, the counter
 * ring 0x15). */
void Effect_StartHitA(u8 *actor);           /* 8001A640 */
void Effect_StartHitB(u8 *actor);           /* 80019D20 */
void Effect_StartBurst(u8 *actor);          /* 8001B320 */
void Effect_StartCounterRing(u8 *actor);    /* 80018BE0 */
extern u8 g_SideEffectFlag[];               /* 8005E670 */

void Actor_StartEffect(u8 *actor, int id)
{
    u8 *fx = actor + 0x15A0;

    *(u16 *)(fx + 0x184) = id;
    switch ((s16)(id - 1)) {
    case 0:
        Effect_StartHitA(actor);
        break;
    case 1:
        fx[0x182] = 0;
        Effect_StartHitB(actor);
        break;
    case 2:
        fx[0x182] = 7;
        Effect_StartHitB(actor);
        break;
    case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
        Effect_StartBurst(actor);
        break;
    case 18:
        Effect_StartBurst(actor);
        g_SideEffectFlag[actor[5]] = 0;
        break;
    case 20:
        Effect_StartCounterRing(actor);
        break;
    }
}

/* ==== 80027A80 Actor_GetAnimStatus (Likely) ===========================================================================
 * 0 while the controller's request wait (+0x44) is positive, else Anim_PeekEndFlags (animation_status.c: bit 0 the
 * clip ends on the next update, bit 1 the clip descriptor's byte 5). */
u32 Anim_PeekEndFlags(u8 *ctrl);            /* 8002A938 */

u32 Actor_GetAnimStatus(u8 *ctrl)
{
    if (*(s32 *)(ctrl + 0x44) > 0)
        return 0;
    return Anim_PeekEndFlags(ctrl);
}

/* ==== 800126B8 Clip_SeekFrame (Likely) ================================================================================
 * Decodes a clip's delta streams up to key `frame` into the sampler block (an actor's +0x830):
 *   +0 the bound clip, +4 u16 (Clip_Bind's argument), +6 u16 the clip's key count, +8 the current key,
 *   +0xC.. the streams' start pointers, +0x180.. 31 channels x 3 stream pointers (0: channel unused),
 *   +0x2F4.. the start values, +0x3EC.. 31 channels x 4 s16 (x, y, z, pad): the decoded values (channel 0 the root).
 * A clip other than the bound one is bound first (Clip_Bind 800124E4); a clip whose key step (byte 6) is 2 or more
 * maps the frame to a key (frame / step; the last frame count - 1 to (count - 2) / step + 1, a signed divide); the key
 * is clamped to count - 1. Going back rewinds (Clip_Rewind 80012654) and decodes forward again. Channel 0 codes are a
 * signed byte or 0x80 + a big-endian 16-bit value; the others a byte - 0x78 (signed 8-bit) or 0xFn + a byte (a signed
 * 12-bit value). Retail quirks: the unreachable divide-by-zero traps; the stream's first pointer decides the channel. */
void Clip_Bind(u8 *clip, u32 arg, u8 *block);              /* 800124E4 */
void Clip_Rewind(u8 *block);                               /* 80012654 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 133 words, 4 bytes shorter;
 * instructions agree up to two swapped registers and one early save. */
typedef struct {                       /* the clip block, as in clip_stream.c */
    u8 *clip;
    u16 unk_04, frames;
    u32 frame;
    u8 unk_0C[0x174];
    u8 *stream[31][3];                 /* +0x180; the poses are at +0x3EC */
} ClipState;
#define BIND_CLIP(block, clip, arg) \
    do { if ((clip) != (block)->clip) Clip_Bind(clip, arg, (u8 *)(block)); } while (0)

void Clip_SeekFrame(ClipState *block, u16 arg, u8 *clip, u32 frame)
{
    u32 ch, k, i;
    u8 step;

    BIND_CLIP(block, clip, arg);
    step = clip[6];
    if (step >= 2) {
        if (frame == block->frames - 1)
            frame = (block->frames - 2) / step + 1;
        else
            frame = frame / step;
    }
    if (frame >= block->frames)
        frame = block->frames - 1;
    if (frame == block->frame)
        return;
    if (frame < block->frame)
        Clip_Rewind((u8 *)block);
    for (ch = 0; ch < 31; ch++) {
        if (block->stream[ch][0] == 0)
            continue;
        for (k = 0; k < 3; k++) {
            u8 *p = block->stream[ch][k];
            s32 sum = 0;

            for (i = 0; i < frame - block->frame; i++) {
                u32 b = *p++;
                s32 v;

                if (ch != 0) {
                    if ((b & 0xF0) == 0xF0) {
                        v = (s32)(((b << 8) | *p++) << 20) >> 20;
                    } else {
                        v = (s8)(b - 0x78);
                    }
                } else if (b == 0x80) {
                    b = *p++;
                    v = (b << 8) | *p++;
                } else {
                    v = (s8)b;
                }
                sum += v;
            }
            *(s16 *)((u8 *)block + ch * 8 + k * 2 + 0x3EC) += sum;
            block->stream[ch][k] = p;
        }
    }
    block->frame = frame;
}

void Copy32Bytes(void *dst, const void *src);              /* 8001F0C8 */

/* ==== 80029D84 ModelNode_DrawIfInFront (Likely) =======================================================================
 * Draws a model-node tree (Model_DrawTreeEntry 80029D4C, the 0x15060-byte frame) only when its view-space depth
 * (the +0x6C matrix's t[2], node + 0x88) >> 2 is 0..0xFFF unsigned, i.e. 0 <= z < 0x4000. */
void Model_DrawTreeEntry(u8 *node);                        /* 80029D4C */

void ModelNode_DrawIfInFront(u8 *node)
{
    if ((u32)(*(s32 *)(node + 0x88) >> 2) < 0x1000)
        Model_DrawTreeEntry(node);
}

/* ==== 8001EEF8 RotMatrixZYX (Confirmed) ===============================================================================
 * The executable's own RotMatrix (hand-written GTE): angles r->vx/vy/vz (& 0xFFF, 4096 = 360 degrees) through the
 * sine table 8004F800 (cos = table + 0x400 entries), m = Rz * Ry * Rx:
 *   [ cy cz   sy sx cz - sz cx   sy cx cz + sz sx ]
 *   [ cy sz   sy sz sx + cz cx   sy sz cx - cz sx ]
 *   [ -sy     cy sx              cy cx            ]
 * computed with three GPF and two GPL (sf=1) and two CPU products, the transfers in the retail order (the GTE register
 * file at every command is part of the proof). Returns m. Leaves m->t alone. */
#include "gte_asm.h"
extern s16 g_SinTable[];                                   /* 8004F800 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 97 words, 68 bytes longer;
 * open: no exact form found yet. */
MATRIX *RotMatrixZYX(const SVECTOR *r, MATRIX *m)
{
    u32 ax = (u16)r->vx & 0xFFF, ay = (u16)r->vy & 0xFFF, az = (u16)r->vz & 0xFFF;
    s32 sx = g_SinTable[ax], cx = g_SinTable[ax + 0x400];
    s32 sy = g_SinTable[ay], cy = g_SinTable[ay + 0x400];
    s32 sz = g_SinTable[az], cz = g_SinTable[az + 0x400];
    s32 m10, m21, m22, m11, m12, czsy;

    gte_mtc2(cy, 8);
    gte_mtc2(sz, 9);
    gte_mtc2(sx, 10);
    gte_mtc2(cx, 11);
    gte_cmd(GTE_GPF12);                                     /* cy * (sz, sx, cx) */
    gte_mtc2(cz, 8);
    gte_mtc2(sy, 9);
    gte_mtc2(-sx, 10);
    gte_mtc2(cx, 11);
    m10 = gte_mfc2(25);
    m21 = gte_mfc2(26);
    m22 = gte_mfc2(27);
    gte_cmd(GTE_GPF12);                                     /* cz * (sy, -sx, cx) */
    gte_mtc2((s32)((u32)sy * (u32)sz) >> 12, 8);
    gte_mtc2(cx, 10);
    gte_mtc2(sx, 11);
    czsy = gte_mfc2(25);
    gte_cmd(GTE_GPL12);                                     /* + sy sz * (., cx, sx) */
    m->m[1][0] = m10;
    m->m[2][1] = m21;
    m->m[2][2] = m22;
    gte_mtc2(sz, 8);
    gte_mtc2(-cx, 10);
    gte_mtc2(sx, 11);
    m12 = gte_mfc2(26);
    m11 = gte_mfc2(27);
    gte_cmd(GTE_GPF12);                                     /* sz * (., -cx, sx) */
    gte_mtc2(czsy, 8);
    gte_mtc2(sx, 10);
    gte_mtc2(cx, 11);
    m->m[1][2] = m12;
    m->m[1][1] = m11;
    gte_cmd(GTE_GPL12);                                     /* + cz sy * (., sx, cx) */
    m->m[2][0] = -sy;
    m->m[0][0] = (s32)((u32)cy * (u32)cz) >> 12;
    m->m[0][1] = gte_mfc2(26);
    m->m[0][2] = gte_mfc2(27);
    return m;
}

/* ==== 80035CFC Vec_ScaleToShort (Likely) ==============================================================================
 * Hand-written: copies the s32 vector in[3] to out[3] and, when a component has fewer than 18 leading sign bits
 * (GTE LZCS / LZCR, the smallest of the three by Min3 80035C9C), shifts all three right (arithmetic) by 18 - that
 * count, so each fits in 15 signed bits (|v| <= 0x4000). Callers: the hit effects (8001876C..80018950). */
s32 Min3(s32 a, s32 b, s32 c);                             /* 80035C9C */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 40 words, 52 bytes longer;
 * reads as PsyQ library or hand-written assembly, not as output of this compiler. */
void Vec_ScaleToShort(const s32 *in, s32 *out)
{
    s32 x = in[0], y = in[1], z = in[2];
    s32 lx, ly, lz, shift;

    gte_mtc2(x, 30);
    lx = gte_mfc2(31);
    gte_mtc2(y, 30);
    out[0] = x;
    out[1] = y;
    ly = gte_mfc2(31);
    gte_mtc2(z, 30);
    out[2] = z;
    lz = gte_mfc2(31);
    shift = 0x12 - Min3(lx, ly, lz);
    if (shift > 0) {
        out[0] = x >> shift;
        out[1] = y >> shift;
        out[2] = z >> shift;
    }
}

/* ==== 80035C9C Min3 (Confirmed) =======================================================================================
 * The smallest of three. Hand-written: it keeps its comparisons in t1 and t2 and uses one of them twice. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 24 words, 16 bytes shorter;
 * hand-written assembly: the results stand in t1 and t2 although v0 is free. */
s32 Min3(s32 a, s32 b, s32 c)
{
    if (a < b) {
        if (b < c || a < c)
            return a;
        return c;
    }
    if (a < c || b < c)
        return b;
    return c;
}

/* ==== 80035D68 Ratio_ScaleToShort (Likely) ============================================================================
 * Hand-written, the same idea as Vec_ScaleToShort for a fraction in[0] / in[1]: shift both numbers right until the longer one
 * fits a signed 16-bit number, 17 - (leading sign bits).
 * Unlike the vector version it does not stop when that count is negative: it tests the sign bits of in[1], which are always
 * at least 1, and not the shift. So a pair that is already short (both below 0x4000) is shifted by the low 5 bits of a
 * negative number, e.g. -1 as 31, and only the signs are left: 0 or -1. Probably a slip; Segment_HitPlane then sees
 * a divisor of 0 and reports "no hit". */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 25 words, 8 bytes longer;
 * hand-written assembly: GTE instructions in t1 to t6. */
void Ratio_ScaleToShort(const s32 *in, s32 *out)
{
    s32 num = in[0], den = in[1];
    s32 num_bits, den_bits, shift;

    gte_mtc2(num, 30);
    out[0] = num;
    out[1] = den;
    num_bits = gte_mfc2(31);
    gte_mtc2(den, 30);
    den_bits = gte_mfc2(31);
    shift = 17 - (num_bits < den_bits ? num_bits : den_bits);
    if (den_bits > 0) {
        out[0] = num >> (shift & 31);
        out[1] = den >> (shift & 31);
    }
}

/* ==== 8002B63C Side_SetBaseMatrix (Likely) ============================================================================
 * Copies the 32-byte matrix to the side's dancer (g_Actors[side].actor + 0x14C4) and, when the side has one, to its
 * companion actor (the second word). Retail callers: the Robo-Z Gold stage overlay (dancers riding the giant). */
extern u8 *g_Actors[][2];                                  /* 80060E30: {actor, companion} per side */

void Side_SetBaseMatrix(int side, const MATRIX *m)
{
    u8 *companion;

    Copy32Bytes(g_Actors[side][0] + 0x14C4, m);
    companion = g_Actors[side][1];
    if (companion != 0)
        Copy32Bytes(companion + 0x14C4, m);
}
