/* Tsutomu_AttackCamera_Start: Tsutomu's overlay, ovl+0x564 (P1 801CCA74) / ovl+0x15C (P2 801D3CC0), USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (201 words; costume 1 and 2 copies identical; the
 * P2 copy is a smaller build: code 0x408 lower, data 0x1CD8 lower relative to its base). Only caller:
 * CharOverlay_HandlerC 801CF59C (P1) with a1 = the attack request's frame count. What it does: fills
 * g_TsutomuActors (Tsutomu_GetActors, tsutomu_041C.c), then places the attack camera's eye and target records at
 * the victim's x (the midpoint with an active companion) and z + h, h = the per-victim framing distance
 * Tsutomu_Framing[victim id] (18 rows, ids 0..17), with 3h / 4h distances, a swing of 3h over frames / 4 steps and
 * a speed (1.5 h * stage scale) >> 8; clears two part words and the camera bytes; the bar value from the side's
 * judge record; on stage kind 11 (Robo-Z Gold's stage) it tells the stage overlay (801E3C1C, code 4). Stated here
 * as FRAMING_H(). Field names: Likely (records not traced to the draw). */

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct {                       /* g_TsutomuActors (P1 801D2284, P2 801D7C00) */
    u8 *self, *self2;                  /* +0 / +4: Tsutomu and his companion slot */
    u8 *victim, *victim2;              /* +8 / +C: the opponent and its companion */
} TsutomuActors;

typedef struct {                       /* eye (P1 801D2294) and target (801D22C4), 0x30 bytes each; Likely */
    s32 x, y, z;                       /* +0 / +4 / +8 */
    s32 pad0;
    s32 dist_a, dist_b, dist_c;        /* +0x10 = 3h, +0x14 = 0, +0x18 = 4h */
    s32 pad1;
    s16 x16;                           /* +0x20 eye: (s16)x; target: 1 */
    s16 swing;                         /* +0x22 3h */
    s16 swing_step;                    /* +0x24 3h / steps */
    s16 speed;                         /* +0x26 (1.5h * stage scale) >> 8 */
    s16 speed_step;                    /* +0x28 speed / steps */
    s16 steps;                         /* +0x2A frames / 4 */
    s16 on;                            /* +0x2C 1 */
    s16 angle;                         /* +0x2E 0 or 0x800 */
} AttackCam;

#define X(a) (*(s32 *)((a) + 0x810))   /* actor world x */
#define Z(a) (*(s32 *)((a) + 0x818))   /* actor world z */

typedef struct {                       /* per-side judge record, 0x32 bytes */
    u8 opaque0[0x1E];
    s16 bar;                           /* +0x1E bar length */
    u8 opaque20[0x12];
} MatchSide;
extern MatchSide g_MatchSide[2];       /* 8005FC18 */
extern u8 *g_StageObject;              /* 8008A2C8 +0 stage kind, +4 stage scale (s16) */
void Stage_Event(int code);            /* 801E3C1C stage overlay entry (kind 11: Robo-Z Gold's stage) */

/* the copy's own data, by side (P2 address = P1 address + 0x597C; the P2() macro selects by OVL_BASE) */
extern s16 Tsutomu_Framing[];          /* 801D14BC (P1) 18 rows, ids 0..17 */
extern TsutomuActors g_TsutomuActors;  /* 801D2284 (P1) */
extern u8 g_TsutomuCamFlags[4];        /* 801D227C (P1) [0] start, [1] 0, [2] on, [3] victim companion active */
extern AttackCam g_TsutomuEye;         /* 801D2294 (P1) */
extern AttackCam g_TsutomuTarget;      /* 801D22C4 (P1) */
extern s16 g_TsutomuPartA[];           /* 801D22F4 (P1) +0x48 / +0x94 cleared */
extern s16 g_TsutomuSteps;             /* 801D2654 (P1) */
extern u8 g_TsutomuCamByte[2];         /* 801D2656 (P1) */
extern s16 g_TsutomuBar;               /* 801D2658 (P1) */
extern s16 Tsutomu_Framing_P2[];       /* 801D6E38 (P2) */
extern TsutomuActors g_TsutomuActors_P2;  /* 801D7C00 (P2) */
extern u8 g_TsutomuCamFlags_P2[4];     /* 801D7BF8 (P2) */
extern AttackCam g_TsutomuEye_P2;      /* 801D7C10 (P2) */
extern AttackCam g_TsutomuTarget_P2;   /* 801D7C40 (P2) */
extern s16 g_TsutomuPartA_P2[];        /* 801D7C70 (P2) */
extern s16 g_TsutomuSteps_P2;          /* 801D7FD0 (P2) */
extern u8 g_TsutomuCamByte_P2[2];      /* 801D7FD2 (P2) */
extern s16 g_TsutomuBar_P2;            /* 801D7FD4 (P2) */
void Tsutomu_GetActors(u8 *chr, TsutomuActors *out);     /* ovl+0x41C (P1) tsutomu_041C.c, runs for real */
void Tsutomu_GetActors_P2(u8 *chr, TsutomuActors *out);  /* ovl+0x14 (P2) */
#if OVL_BASE == 0x801D3B64u
#define P2(x) x##_P2
#define Tsutomu_Framing P2(Tsutomu_Framing)
#define g_TsutomuActors P2(g_TsutomuActors)
#define g_TsutomuCamFlags P2(g_TsutomuCamFlags)
#define g_TsutomuEye P2(g_TsutomuEye)
#define g_TsutomuTarget P2(g_TsutomuTarget)
#define g_TsutomuPartA P2(g_TsutomuPartA)
#define g_TsutomuSteps P2(g_TsutomuSteps)
#define g_TsutomuCamByte P2(g_TsutomuCamByte)
#define g_TsutomuBar P2(g_TsutomuBar)
#define Tsutomu_GetActors P2(Tsutomu_GetActors)
#endif

#define STAGE_KIND(o) ((o)[0])
#define STAGE_SCALE(o) (*(s16 *)((o) + 4))

#define FRAMING_H(v) Tsutomu_Framing[(v)[4]]   /* retail: re-read at every use */

void Tsutomu_AttackCamera_Start(u8 *chr, u32 frames)
{
    u16 steps;
    s32 bar;

    Tsutomu_GetActors(chr, &g_TsutomuActors);
    g_TsutomuCamFlags[0] = 1;
    g_TsutomuCamFlags[3] = 0;
    if (g_TsutomuActors.victim2 != 0 && g_TsutomuActors.victim2[0] == 1)
        g_TsutomuCamFlags[3] = 1;
    g_TsutomuCamFlags[2] = 1;
    g_TsutomuCamFlags[1] = 0;
    steps = frames >> 2;
    g_TsutomuEye.on = 1;
    g_TsutomuEye.x = X(g_TsutomuActors.victim);
    g_TsutomuSteps = steps;
    g_TsutomuEye.z = Z(g_TsutomuActors.victim) + FRAMING_H(g_TsutomuActors.victim);
    g_TsutomuEye.y = 0;
    if (g_TsutomuActors.victim2 != 0 && g_TsutomuActors.victim2[0] == 1)
        g_TsutomuEye.x = (X(g_TsutomuActors.victim) + X(g_TsutomuActors.victim2)) >> 1;
    g_TsutomuEye.x16 = g_TsutomuEye.x;
    g_TsutomuEye.dist_a = FRAMING_H(g_TsutomuActors.victim) * 3;
    g_TsutomuEye.dist_b = 0;
    g_TsutomuEye.dist_c = FRAMING_H(g_TsutomuActors.victim) * 4;
    g_TsutomuEye.swing = FRAMING_H(g_TsutomuActors.victim) * 3;
    g_TsutomuEye.swing_step = g_TsutomuEye.swing / steps;           /* retail: break 7 when steps == 0 */
    g_TsutomuEye.speed = (FRAMING_H(g_TsutomuActors.victim) * 3 >> 1) * STAGE_SCALE(g_StageObject) >> 8;
    g_TsutomuEye.steps = steps;
    g_TsutomuEye.speed_step = g_TsutomuEye.speed / steps;           /* retail: break 7 when steps == 0 */
    g_TsutomuEye.angle = 0;
    g_TsutomuTarget.x16 = 1;
    g_TsutomuTarget.x = g_TsutomuEye.x;
    g_TsutomuTarget.y = g_TsutomuEye.y;
    g_TsutomuTarget.z = g_TsutomuEye.z + (s16)(FRAMING_H(g_TsutomuActors.victim) >> 2);
    g_TsutomuTarget.dist_a = FRAMING_H(g_TsutomuActors.victim) * 3;
    g_TsutomuTarget.dist_b = 0;
    g_TsutomuTarget.dist_c = FRAMING_H(g_TsutomuActors.victim) * 4;
    g_TsutomuPartA[0x48 / 2] = 0;
    g_TsutomuPartA[0x94 / 2] = 0;
    g_TsutomuCamByte[1] = 0;
    g_TsutomuCamByte[0] = 0;
    bar = g_MatchSide[chr[5]].bar >> 3;
    g_TsutomuBar = bar * 6;
    if (STAGE_KIND(g_StageObject) == 11)
        Stage_Event(4);
}
