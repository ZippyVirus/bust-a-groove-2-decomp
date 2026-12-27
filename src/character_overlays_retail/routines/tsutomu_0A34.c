/* Tsutomu_AttackCamera_Reframe: Tsutomu's overlay, ovl+0xA34 (P1 801CCF44) / ovl+0x62C (P2 801D4190), USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (222 words, leaf; costume 1 and 2 copies
 * identical; the P2 copy is a smaller build: code 0x408 lower, data 0x1CD8 lower relative to its base). Only
 * caller: the per-frame update (jal at 801CE308, P1). What it does: re-places the attack camera on the victim
 * stored by the attack start (g_TsutomuActors.victim): eye and target at the victim's x (midpoint with an active
 * companion), eye at z + 2h, the 3h / 4h distances, speed 1.5h, angle 0 when the side's judge flags bit 0 is set
 * (else 0x800); h = Tsutomu_Framing[victim id], re-read at every use (14 reads). On stage kind 11 (Robo-Z Gold's
 * stage): a victim on the other side than the giant (g_Stage11Side, stage overlay 801EA08C) is framed at 1/14 (z +
 * 2h/14, speed 4h/14, target + (h/4)/14); the giant itself at z + h with speed (1.5h * stage scale) >> 8. Robo-Z
 * (1G)'s stage sets them for a tiny dancer). FRAMING_H() below. */

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;

typedef struct {                       /* g_TsutomuActors (P1 801D2284, P2 801D7C00) */
    u8 *self, *self2;
    u8 *victim, *victim2;              /* +8 / +C: the opponent and its companion */
} TsutomuActors;

typedef struct {                       /* eye (P1 801D2294) and target (801D22C4), 0x30 bytes each; Likely */
    s32 x, y, z;                       /* +0 / +4 / +8 */
    s32 pad0;
    s32 dist_a, dist_b, dist_c;        /* +0x10 = 3h, +0x14 = 0, +0x18 = 4h */
    s32 pad1;
    s16 x16;                           /* +0x20 */
    s16 swing;                         /* +0x22 3h */
    s16 swing_step;                    /* +0x24 */
    s16 speed;                         /* +0x26 */
    s16 speed_step;                    /* +0x28 */
    s16 steps;                         /* +0x2A */
    s16 on;                            /* +0x2C */
    s16 angle;                         /* +0x2E 0 or 0x800 */
} AttackCam;

#define X(a) (*(s32 *)((a) + 0x810))
#define Z(a) (*(s32 *)((a) + 0x818))

typedef struct {                       /* per-side judge record, 0x32 bytes */
    u8 opaque0[0x26];
    u16 flags;                         /* +0x26 bit 0 picks the camera angle */
    u8 opaque28[0xA];
} MatchSide;
extern MatchSide g_MatchSide[2];       /* 8005FC18 */
extern u8 *g_StageObject;              /* 8008A2C8 +0 stage kind, +4 stage scale (s16); */
extern s8 g_Stage11Side;               /* 801EA08C stage-11 overlay: the giant's side */

extern s16 Tsutomu_Framing[];          /* 801D14BC (P1) 18 rows, ids 0..17 */
extern TsutomuActors g_TsutomuActors;  /* 801D2284 (P1) */
extern u8 g_TsutomuCamFlags[4];        /* 801D227C (P1) [2] on */
extern AttackCam g_TsutomuEye;         /* 801D2294 (P1) */
extern AttackCam g_TsutomuTarget;      /* 801D22C4 (P1) */
extern s16 Tsutomu_Framing_P2[];       /* 801D6E38 (P2) */
extern TsutomuActors g_TsutomuActors_P2;  /* 801D7C00 (P2) */
extern u8 g_TsutomuCamFlags_P2[4];     /* 801D7BF8 (P2) */
extern AttackCam g_TsutomuEye_P2;      /* 801D7C10 (P2) */
extern AttackCam g_TsutomuTarget_P2;   /* 801D7C40 (P2) */
#if OVL_BASE == 0x801D3B64u
#define P2(x) x##_P2
#define Tsutomu_Framing P2(Tsutomu_Framing)
#define g_TsutomuActors P2(g_TsutomuActors)
#define g_TsutomuCamFlags P2(g_TsutomuCamFlags)
#define g_TsutomuEye P2(g_TsutomuEye)
#define g_TsutomuTarget P2(g_TsutomuTarget)
#endif

#define STAGE_KIND(o) ((o)[0])
#define STAGE_SCALE(o) (*(s16 *)((o) + 4))

#define FRAMING_H(v) Tsutomu_Framing[(v)[4]]   /* retail: re-read at every use */

void Tsutomu_AttackCamera_Reframe(u8 *chr)
{
    g_TsutomuCamFlags[2] = 1;
    g_TsutomuEye.x = X(g_TsutomuActors.victim);
    g_TsutomuEye.y = 0;
    if (g_TsutomuActors.victim2 != 0 && g_TsutomuActors.victim2[0] == 1)
        g_TsutomuEye.x = (X(g_TsutomuActors.victim) + X(g_TsutomuActors.victim2)) >> 1;
    g_TsutomuEye.x16 = g_TsutomuEye.x;
    g_TsutomuTarget.x = g_TsutomuEye.x;
    g_TsutomuTarget.y = g_TsutomuEye.y;
    if (g_MatchSide[chr[5]].flags & 1)
        g_TsutomuEye.angle = 0;
    else
        g_TsutomuEye.angle = 0x800;
    g_TsutomuEye.z = Z(g_TsutomuActors.victim) + FRAMING_H(g_TsutomuActors.victim) * 2;
    g_TsutomuEye.dist_a = FRAMING_H(g_TsutomuActors.victim) * 3;
    g_TsutomuEye.dist_b = 0;
    g_TsutomuEye.dist_c = FRAMING_H(g_TsutomuActors.victim) * 4;
    g_TsutomuEye.speed = FRAMING_H(g_TsutomuActors.victim) * 3 >> 1;
    g_TsutomuEye.swing = FRAMING_H(g_TsutomuActors.victim) * 3;
    g_TsutomuTarget.z = g_TsutomuEye.z + (s16)(FRAMING_H(g_TsutomuActors.victim) >> 2);
    g_TsutomuTarget.dist_a = FRAMING_H(g_TsutomuActors.victim) * 3;
    g_TsutomuTarget.dist_b = 0;
    g_TsutomuTarget.dist_c = FRAMING_H(g_TsutomuActors.victim) * 4;
    if (STAGE_KIND(g_StageObject) == 11) {
        if (g_TsutomuActors.victim[5] != g_Stage11Side) {
            /* the rider (not the giant): framed at 1/14 (the compiler divides by multiplying with 0x92492493) */
            g_TsutomuEye.z = Z(g_TsutomuActors.victim) + (FRAMING_H(g_TsutomuActors.victim) << 1) / 14;
            g_TsutomuEye.speed = (FRAMING_H(g_TsutomuActors.victim) * 8 >> 1) / 14;
            g_TsutomuTarget.z = g_TsutomuEye.z + (s16)((s16)(FRAMING_H(g_TsutomuActors.victim) >> 2) / 14);
        } else {
            g_TsutomuEye.speed = (FRAMING_H(g_TsutomuActors.victim) * 3 >> 1) * STAGE_SCALE(g_StageObject) >> 8;
            g_TsutomuEye.z = Z(g_TsutomuActors.victim) + FRAMING_H(g_TsutomuActors.victim);
            g_TsutomuTarget.z = g_TsutomuEye.z + (s16)(FRAMING_H(g_TsutomuActors.victim) >> 2);
        }
    }
}
