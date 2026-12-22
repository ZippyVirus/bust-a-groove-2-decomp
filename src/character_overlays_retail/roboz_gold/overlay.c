/*
 * overlay.c -- BAG2 USA Robo-Z Gold's character overlay (id 11), reconstructed in C.
 *
 * RETAIL RECONSTRUCTION (2026-12-06). Source: BUST2.BIN row 103 child 1 (P1, costume 1; costume 2 is byte-identical)
 * and row 104 child 0 (P2), DBI_ body 0x5A70 bytes loaded at 801CC510 (P1) / 801D3B64 (P2), bss 0x1BE2 bytes after
 * it. The two bodies are the same code apart from relocated overlay addresses, the leading word (9 + 19 * side + 11:
 * 0x14 / 0x27) and seven per-side code words (his executable texture record set 80053DEC / 80053EAC, five times; the
 * ball's prop model g_PropNodesP1 / P2, twice). This one source is both sides: build with -DBAG2_SIDE=0 or 1. Every
 * routine is checked against the untouched retail bytes in unicorn (BAG2CE tools/test_bag2_character_overlays.py, row Robo-Z
 * Gold). 13 of the 53
 * routines compile to the retail words under CC1PSX 2.95.2 -O2 -G0; the rest are behavioural matches (README.md).
 *
 * What Robo-Z Gold's overlay does (plain words in src/character_overlays_retail/roboz_gold/README.md)
 *   - Attack: two channels, each an eleven-state machine (a function table in the data block): energy gathers at his
 *     hand slot 1 while four electric bolts close in round the opponent; a ball (the prop model: on screen, his giant golden fist)
 *     is thrown up, homes in on the opponent, lands and is judged: a hit bursts it (debris and a growing flash), a counter sends it back.
 *   - Motions from his clips' hand codes: a part of his model (node 12) shrinks away, he spins his head, takes off on
 *     a smoking rocket and comes back, and on stage 11 sinks into the floor among rising rings.
 *   - Event: hand shapes on his two arms, hiding three nodes, camera shake, vibration hooks.
 *
 * Routine map (USA P1 offsets; 53 routines, code +0xC0..+0x4C54; +0x4..+0xC0 is read-only data: two vectors, the
 * jump table of MotionEvent (33 entries), a vector and the jump table of SmokeAdd (5 entries)):
 *   RoboZGold_GetActors     +0x00C0               RoboZGold_Sprite         +0x20E4  (bag2_sprites.c)
 *   RoboZGold_SwapActors    +0x013C               RoboZGold_Quad           +0x2484
 *   RoboZGold_AttackReset   +0x0160               RoboZGold_MotionReset    +0x273C
 *   RoboZGold_AttackStart   +0x022C               RoboZGold_MotionEvent    +0x286C  (switch, 33 cases)
 *   RoboZGold_AttackUpdate  +0x0324               RoboZGold_MotionUpdate   +0x2A34
 *   RoboZGold_StateIdle     +0x04E0  (state 0)    RoboZGold_MotionDraw     +0x2ABC
 *   RoboZGold_StateCharge   +0x04E8  (1)          RoboZGold_Shrink         +0x2B60
 *   RoboZGold_StateLaunch   +0x0788  (2)          RoboZGold_Spin           +0x2BD4
 *   RoboZGold_StateThrow    +0x0914  (3)          RoboZGold_Rocket         +0x2D3C
 *   RoboZGold_StateHome     +0x0AA4  (4)          RoboZGold_SparkAdd       +0x2FD4
 *   RoboZGold_StateLand     +0x0C00  (5)          RoboZGold_SparksDraw     +0x3244
 *   RoboZGold_StateJudge    +0x0D24  (6)          RoboZGold_SmokeAdd       +0x33E8  (switch, 5 cases)
 *   RoboZGold_StateHit      +0x0F40  (9)          RoboZGold_SmokeDraw      +0x39DC
 *   RoboZGold_StateEnd      +0x1140  (10)         RoboZGold_Sink           +0x3D04
 *   RoboZGold_StateMiss     +0x1184  (7)          RoboZGold_RingSpawn      +0x3EB0
 *   RoboZGold_StateCounter  +0x11E4  (8)          RoboZGold_RingsUpdate    +0x4148
 *   RoboZGold_TrailAdd      +0x1344               RoboZGold_RingDraw       +0x42F0
 *   RoboZGold_BoltsInit     +0x13D4               RoboZGold_NodeMap        +0x4698  g_CharSetup[side][11]
 *   RoboZGold_ChargeAdd     +0x14E0               RoboZGold_Event          +0x47B0  g_ActorEventHandlers[side][11]
 *   RoboZGold_DebrisAdd     +0x1560               RoboZGold_AttackEvent    +0x4A48  g_CharAttackEventTable[side][11]
 *   RoboZGold_BurstStart    +0x1608               RoboZGold_PrePose        +0x4A70  g_CharPrePoseTable[side][11]
 *   RoboZGold_TrailDraw     +0x164C               RoboZGold_PostPose       +0x4A90  g_CharPostPoseTable[side][11]
 *   RoboZGold_BoltsDraw     +0x1740               RoboZGold_Setup          +0x4ABC  g_CharInit[side][11]
 *   RoboZGold_ChargeDraw    +0x1A38
 *   RoboZGold_DebrisDraw    +0x1B5C
 *   RoboZGold_BurstDraw     +0x1C94
 *   RoboZGold_BallDraw      +0x1DA8
 *   RoboZGold_BallAim       +0x1EF8
 *   RoboZGold_Approach      +0x1F94
 *   RoboZGold_Steer         +0x2018
 * Data: +0x4C54..+0x5A70; bss: one global per field (bag2_usa.h, OVL).
 */
#include "../bag2_usa.h"

#ifndef BAG2_SIDE
#define BAG2_SIDE 0
#endif
#define ROBO_ID     11
#if BAG2_SIDE == 0
#define TEX         ((u8 *)0x80053DEC) /* per-side words: his texture records (records 1 and 2) */
#define PROP_NODES  g_PropNodesP1      /* per-side words: the ball's prop model */
#else
#define TEX         ((u8 *)0x80053EAC)
#define PROP_NODES  g_PropNodesP2
#endif
#define FX_TEX      ((u8 *)0x80055FCC) /* the executable's effect texture records (u, v +0xE; CLUT +0x14) */
#define FX_TEX_B    ((u8 *)0x8005605C)
#define RING_TEX    ((u8 *)0x80055E44)
#define SFX_THROW   0x1B07
#define SFX_HIT     0x1B08
#define SFX_CHARGE  0x1B09

#define SIDE(a)     ((a)[ACT_SIDE])
#define MS(s, f, t) AT(g_MatchSide[s], f, t)
#define STAGE11     (g_StageObject[0] == 11)
#define STAGE_SIZE  AT(g_StageObject, 4, s16)   /* the stage's effect size (stage record +4) */
#define NODES(a)    AT(a, ACT_NODES, u8 *)
#define NODE_N(n, k) ((n) + (k) * NODE_SIZE)
#define ACTIVE(a)   ((AT(a, ACT_FLAGS, u32) & 0xFFFFFF) == 0x10101)
#define ON_STAGE11_SIDE(a) (STAGE11 && SIDE(a) == g_Stage11Side)

extern MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);                    /* 8004633C libgte */
extern MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);                 /* 800465CC libgte */
extern void Actor_SendEvent(u8 *actor, int event);                  /* 80030600: to the actor's event handler */
extern s32 SquareRoot0(s32 a);                                       /* 800452DC libgte (Likely) */
extern s32 g_CameraShake;                                            /* 8005E4C8 frames of camera shake left */

/* ---- read-only data (+0x4..+0xC0) ---- */
static const SVECTOR robo_rise = {0, 0x800, 0, 0};     /* +0x04 the charge particles' offset before turning */
static const SVECTOR robo_burst = {0, 0x400, 0, 0};    /* +0x0C the hit's (unused) burst offset */
static const VECTOR robo_up = {0, 0x1000, 0, 0};       /* +0x98 the smoke's direction before turning */

/* ---- bss: +0x5A70 (P1 801D1F80, P2 801D95D4); the loader zeroes it ---- */
typedef struct {            /* the thrown ball, 0x28 bytes */
    SVECTOR pos;            /* +0x00 */
    SVECTOR vel;            /* +0x08 */
    SVECTOR target;         /* +0x10 */
    SVECTOR rot;            /* +0x18 from the velocity (BallAim) */
    u8 pad20[8];
} Ball;
_Static_assert(sizeof(Ball) == 0x28, "retail ball record");

typedef struct {            /* a particle, 0x28 bytes: kind 1 the ball's trail, 2 the charge, 5 the debris */
    SVECTOR pos;            /* +0x00 */
    SVECTOR vel;            /* +0x08 (debris) */
    u8 pad10[8];
    s16 extra[2];           /* +0x18 written by TrailAdd / DebrisAdd, never read */
    s16 angle;              /* +0x1C the sprite's turn (trail: also its age) */
    u8 pad1e[2];
    u8 on;                  /* +0x20 */
    u8 r, g, b;             /* +0x21 */
    s16 kind;               /* +0x24 */
    u8 pad26[2];
} Part;
_Static_assert(sizeof(Part) == 0x28, "retail particle record");

typedef struct {            /* an electric bolt round the opponent, 0x14 bytes */
    SVECTOR pos;            /* +0x00 offset from the opponent, closing on `to` */
    SVECTOR to;             /* +0x08 */
    s16 row;                /* +0x10 the CLUT row offset (0x40 a row) */
    u8 pad12[2];
} Bolt;
_Static_assert(sizeof(Bolt) == 0x14, "retail bolt record");

typedef struct {            /* the hit's flash, 0x10 bytes */
    SVECTOR pos;            /* +0x00 */
    u32 frame;              /* +0x08 16.16: the cell shown (0..15) in the high half */
    s16 size;               /* +0x0C */
    s16 on;                 /* +0x0E */
} Burst;
_Static_assert(sizeof(Burst) == 0x10, "retail flash record");

typedef struct {            /* a smoke puff or spark of the rocket and the sink, 0x2C bytes */
    VECTOR pos;             /* +0x00 */
    VECTOR vel;             /* +0x10 (x 4096) */
    s16 age;                /* +0x20 */
    s16 cell;               /* +0x22 */
    s16 life;               /* +0x24 also its brightness */
    s16 size;               /* +0x26 */
    u8 on;                  /* +0x28 */
    u8 kind;                /* +0x29 0 hand spark, 1 / 2 rocket smoke, 3 body smoke, 4 floor smoke */
    u8 pad2a[2];
} Smoke;
_Static_assert(sizeof(Smoke) == 0x2C, "retail smoke record");

typedef struct {            /* a rising ring of light (stage 11's sink), 0x98 bytes */
    SVECTOR pos;            /* +0x00 */
    SVECTOR pt[16];         /* +0x08 0..7 the upper edge (its radius grows), 8..15 the lower */
    u16 angle;              /* +0x88 the first point's angle */
    u16 t;                  /* +0x8A 0..0x800: the rise and fall */
    s16 unused8c;           /* +0x8C set by RingSpawn, never read */
    s16 height_max;         /* +0x8E */
    s16 height;             /* +0x90 */
    s16 radius;             /* +0x92 the upper edge's */
    s16 grow;               /* +0x94 */
    u8 bright;              /* +0x96 */
    u8 on;                  /* +0x97 */
} Ring;
_Static_assert(sizeof(Ring) == 0x98, "retail ring record");

typedef struct {            /* a spark from the rocket's nozzle, 0x18 bytes (final_link/robo_z_gold_3244.c) */
    s32 x, y, z, pad;       /* +0x00 */
    s16 life;               /* +0x10 also the grey level */
    s16 frame;              /* +0x12 0..3 */
    s16 size;               /* +0x14 */
    u8 on;                  /* +0x16 */
    u8 big;                 /* +0x17 32 x 32 frames */
} Spark;
_Static_assert(sizeof(Spark) == 0x18, "retail spark record");

OVL(0x5A70) u8 roboz_gold_hand_a;        /* +0x000 the node arm A holds (16, 20, 22) */
OVL(0x5A71) u8 roboz_gold_hand_b;        /* +0x001 the node arm B holds (19, 21, 23): the attack starts there */
OVL(0x5A72) u8 roboz_gold_pad002[6];
OVL(0x5A78) s32 roboz_gold_state[2];     /* +0x008 the channels */
OVL(0x5A80) s32 roboz_gold_frames[2];    /* +0x010 */
OVL(0x5A88) s32 roboz_gold_timer[2];     /* +0x018 */
OVL(0x5A90) u8 roboz_gold_unused020[0xC0];  /* +0x020 cleared by AttackReset, never read */
OVL(0x5B50) Ball roboz_gold_ball;        /* +0x0E0 */
OVL(0x5B78) u8 roboz_gold_pad108[8];
OVL(0x5B80) Part roboz_gold_part[16];    /* +0x110 */
OVL(0x5E00) Bolt roboz_gold_bolt[4];     /* +0x390 */
OVL(0x5E50) u8 roboz_gold_unused3e0[0x50];  /* +0x3E0 cleared with the bolts, never read */
OVL(0x5EA0) u8 *roboz_gold_actor[4];     /* +0x430 */
OVL(0x5EB0) Burst roboz_gold_burst;      /* +0x440 */
OVL(0x5EC0) u8 roboz_gold_rider;         /* +0x450 stage 11: the hit is shown on the other side */
/* +0x451 0 none, 1..5 the rocket, 10 the spin, 0x14 the shrink, 100..102 the sink */
OVL(0x5EC1) u8 roboz_gold_motion;
OVL(0x5EC2) u8 roboz_gold_pad452[2];
OVL(0x5EC4) s32 roboz_gold_motion_timer;  /* +0x454 */
OVL(0x5EC8) u16 roboz_gold_spin;         /* +0x458 */
OVL(0x5ECA) u8 roboz_gold_swapped;       /* +0x45A the spin has put the head back */
OVL(0x5ECB) u8 roboz_gold_pad45b;
OVL(0x5ECC) u16 roboz_gold_shrink;       /* +0x45C the shrink's angle (0x400..0x800) */
OVL(0x5ECE) u8 roboz_gold_pad45e[2];
OVL(0x5ED0) Smoke roboz_gold_smoke[64];  /* +0x460 */
OVL(0x69D0) Ring roboz_gold_ring[16];    /* +0xF60 */
OVL(0x7350) Spark roboz_gold_spark[32];  /* +0x18E0 */
OVL(0x7650) u16 roboz_gold_unused1be0;   /* +0x1BE0 cleared by MotionReset, never read */

int RoboZGold_StateIdle(u8 *a, int ch);
int RoboZGold_StateCharge(u8 *a, int ch);
int RoboZGold_StateLaunch(u8 *a, int ch);
int RoboZGold_StateThrow(u8 *a, int ch);
int RoboZGold_StateHome(u8 *a, int ch);
int RoboZGold_StateLand(u8 *a, int ch);
int RoboZGold_StateJudge(u8 *a, int ch);
int RoboZGold_StateMiss(u8 *a, int ch);
int RoboZGold_StateCounter(u8 *a, int ch);
int RoboZGold_StateHit(u8 *a, int ch);
int RoboZGold_StateEnd(u8 *a, int ch);

/* ---- data (+0x4C54..+0x5A70) ---- */
#define CMD_WORD_COUNT 1270

#define W(k) (&roboz_gold_cmd_words[k])
#include "commands.inc"

OVL(0x4C54) SVECTOR roboz_gold_ball_scale = {1000, 1000, 1000, 0};  /* +0x000 +0x4C54 the ball model's scale (x 4) */
/* +0x008 +0x4C5C */
OVL(0x4C5C) int (*roboz_gold_state_fn[11])(u8 *a, int ch) =
    {RoboZGold_StateIdle, RoboZGold_StateCharge, RoboZGold_StateLaunch, RoboZGold_StateThrow,
    RoboZGold_StateHome, RoboZGold_StateLand, RoboZGold_StateJudge, RoboZGold_StateMiss,
    RoboZGold_StateCounter, RoboZGold_StateHit, RoboZGold_StateEnd};
OVL(0x4C88) u8 roboz_gold_glow[4] = {0};  /* +0x034 +0x4C88 the bolts' glow colour, stepped each frame it shows */
/* +0x038 +0x4C8C the flash's cells (u, v, w, h) */
OVL(0x4C8C) u8 roboz_gold_burst_cell[16][4] =
    {{0x90, 0x00, 0x12, 0x12}, {0xA2, 0x00, 0x14, 0x14}, {0xB6, 0x00, 0x18, 0x18},
    {0xCE, 0x00, 0x1E, 0x1E}, {0x40, 0x20, 0x22, 0x22}, {0x62, 0x20, 0x24, 0x24},
    {0x86, 0x18, 0x28, 0x28}, {0xAE, 0x1E, 0x2A, 0x2A}, {0x00, 0x40, 0x2E, 0x2E},
    {0x2E, 0x44, 0x34, 0x34}, {0x62, 0x46, 0x38, 0x36}, {0x9A, 0x48, 0x3A, 0x36},
    {0x00, 0x78, 0x3E, 0x36}, {0x3E, 0x7C, 0x3E, 0x3E}, {0x7C, 0x80, 0x40, 0x3E},
    {0xBC, 0x80, 0x40, 0x40}};
/* +0x078 +0x4CCC the smoke's cells in the effect texture */
OVL(0x4CCC) u8 roboz_gold_smoke_cell[16][4] =
    {{0x00, 0x02, 0x0F, 0x0B}, {0x10, 0x02, 0x0F, 0x0B}, {0x1F, 0x02, 0x10, 0x0C},
    {0x2F, 0x01, 0x11, 0x0E}, {0x41, 0x00, 0x15, 0x10}, {0x5A, 0x02, 0x1B, 0x13},
    {0x77, 0x01, 0x20, 0x18}, {0x98, 0x02, 0x28, 0x1C}, {0xC0, 0x02, 0x28, 0x1D},
    {0x00, 0x12, 0x28, 0x1D}, {0x28, 0x12, 0x28, 0x1D}, {0x50, 0x1B, 0x28, 0x1C},
    {0x78, 0x22, 0x28, 0x1D}, {0xA0, 0x23, 0x28, 0x1D}, {0xC8, 0x22, 0x28, 0x1D},
    {0x00, 0x2F, 0x27, 0x19}};
/* +0x0B8 +0x4D0C the command lists (commands.inc) */
OVL(0x4D0C) u16 roboz_gold_cmd_words[CMD_WORD_COUNT] = {CMD_WORDS};
OVL(0x56F8) u16 *roboz_gold_cmd_easy_short[43] = {CMD_EASY_SHORT};  /* +0xAA4 +0x56F8 */
OVL(0x57A4) u16 *roboz_gold_cmd_easy_long[31] = {CMD_EASY_LONG};
OVL(0x5820) u16 *roboz_gold_cmd_normal_short[43] = {CMD_NORMAL_SHORT};
OVL(0x58CC) u16 *roboz_gold_cmd_normal_long[31] = {CMD_NORMAL_LONG};
OVL(0x5948) u16 *roboz_gold_cmd_mix_short[43] = {CMD_MIX_SHORT};
OVL(0x59F4) u16 *roboz_gold_cmd_mix_long[31] = {CMD_MIX_LONG};

void RoboZGold_GetActors(u8 *a, u8 **out);
int RoboZGold_TrailAdd(SVECTOR *pos, s16 x, s16 y, s16 angle);
int RoboZGold_BoltsInit(void);
int RoboZGold_ChargeAdd(SVECTOR *pos);
int RoboZGold_DebrisAdd(SVECTOR *pos, s16 vx, s16 vy, s16 vz, s16 angle);
int RoboZGold_BurstStart(SVECTOR *pos);
int RoboZGold_TrailDraw(void);
int RoboZGold_BoltsDraw(void);
int RoboZGold_ChargeDraw(SVECTOR *target);
int RoboZGold_DebrisDraw(void);
int RoboZGold_BurstDraw(void);
int RoboZGold_BallDraw(SVECTOR *pos, SVECTOR *scale, SVECTOR *rot);
int RoboZGold_BallAim(Ball *b);
int RoboZGold_Approach(SVECTOR *p, SVECTOR *t, u32 shift);
int RoboZGold_Steer(SVECTOR *p, SVECTOR *v, SVECTOR *t, s16 ax, s16 ay, s16 az);
int RoboZGold_Quad(u8 r, u8 g, u8 b, SVECTOR *p0, SVECTOR *p1, u8 u, u8 v, u16 clut, u8 w, u8 h, u16 tpage,
                   s32 semi, u32 turn, s32 otofs, u32 *ot);
void RoboZGold_RingSpawn(u8 *a, u8 kind);
void RoboZGold_RingDraw(Ring *r, u32 *ot);
void RoboZGold_SmokeAdd(u8 *a, u8 kind, s8 count);
void RoboZGold_Event(u8 *a, u32 code);

#define BAG2_SPRITE_TURNED
#define CHR(n) RoboZGold_##n
#include "../bag2_sprites.c"

/* ---- the attack ---- */

/* +0xC0: Robo-Z Gold, his companion, the opponent, its companion. */
void RoboZGold_GetActors(u8 *a, u8 **out)
{
    out[0] = g_DancerObjects[SIDE(a)][0];
    out[1] = g_DancerObjects[SIDE(a)][1];
    out[2] = g_DancerObjects[SIDE(a) ^ 1][0];
    out[3] = g_DancerObjects[SIDE(a) ^ 1][1];
}

/* +0x13C: a counter swaps the pairs. */
void RoboZGold_SwapActors(u8 **p)
{
    u8 *t;

    t = p[0];
    p[0] = p[2];
    p[2] = t;
    t = p[1];
    p[1] = p[3];
    p[3] = t;
}

/* +0x160 (Setup): ball, particles, flash, bolts cleared; both channels idle. */
void RoboZGold_AttackReset(u8 *a)
{
    memset(&roboz_gold_ball, 0, sizeof(roboz_gold_ball));
    memset(roboz_gold_part, 0, sizeof(roboz_gold_part));
    memset(&roboz_gold_burst, 0, sizeof(roboz_gold_burst));
    memset(roboz_gold_bolt, 0, 0xA0);
    memset(roboz_gold_unused020, 0, sizeof(roboz_gold_unused020));
    roboz_gold_rider = 0;
    roboz_gold_timer[1] = 0;
    roboz_gold_timer[0] = 0;
    roboz_gold_frames[1] = 0;
    roboz_gold_frames[0] = 0;
    roboz_gold_state[1] = 0;
    roboz_gold_state[0] = 0;
    RoboZGold_GetActors(a, roboz_gold_actor);
}

/* +0x22C (AttackEvent): channel 0 if idle, else channel 1; the bolts round the opponent; sound 0x1B09. */
void RoboZGold_AttackStart(u8 *a, int frames)
{
    SVECTOR p;

    RoboZGold_GetActors(a, roboz_gold_actor);
    if (STAGE11)
        Stage11_Event3C1C(1);
    if (roboz_gold_state[0] == 0) {
        roboz_gold_state[0] = 1;
        roboz_gold_timer[0] = 0;
        roboz_gold_frames[0] = frames;
    } else {
        roboz_gold_state[1] = 1;
        roboz_gold_timer[1] = 0;
        roboz_gold_frames[1] = frames;
    }
    roboz_gold_rider = 0;
    p.vx = 0;
    p.vy = 0;
    p.vz = 0;
    Effect_DancerPoint(&p, &p, SIDE(roboz_gold_actor[2]));
    RoboZGold_BoltsInit();
    Sfx_Play(SFX_CHARGE, -1, -1, -1);
}

/* +0x324 (PostPose): the particles and the flash drawn and moved (the charge toward his hand slot 1), then each
 * channel's state routine (data table); stage 11's rider flag. */
void RoboZGold_AttackUpdate(u8 *a)
{
    SVECTOR p;
    MATRIX m;
    u32 k = roboz_gold_hand_b;
    s32 ch;

    p.vx = AT(NODE_N(NODES(roboz_gold_actor[0]), k), 0x40, s16);
    p.vy = AT(NODE_N(NODES(roboz_gold_actor[0]), k), 0x44, s16);
    p.vz = AT(NODE_N(NODES(roboz_gold_actor[0]), k), 0x48, s16);
    Effect_DancerPoint(&p, &p, SIDE(roboz_gold_actor[0]));
    CompMatrix(&g_CameraView, (MATRIX *)(g_StageObject + 0x34), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RoboZGold_ChargeDraw(&p);
    RoboZGold_DebrisDraw();
    RoboZGold_TrailDraw();
    RoboZGold_BurstDraw();
    for (ch = 0; ch < 2; ch++)
        roboz_gold_state_fn[roboz_gold_state[ch]](a, ch);
    if (roboz_gold_rider != 0 && STAGE11)
        roboz_gold_rider ^= Stage11_Event3C78(1, 0, 0, 0);
}

/* State 0: nothing. */
int RoboZGold_StateIdle(u8 *a, int ch)
{
    return 1;
}

/* State 1: a charge particle appears at a random turn round his hand slot 1 (0x800 out) each frame; the bolts close
 * in; at 3/8 of the request the bolts brighten and the ball starts at the hand. */
int RoboZGold_StateCharge(u8 *a, int ch)
{
    SVECTOR v = robo_rise, p, r;
    MATRIX m = g_IdentityMatrix;
    u8 *n = NODE_N(NODES(a), roboz_gold_hand_b);
    s32 k, flag, f;

    p.vx = AT(n, 0x40, s16);
    p.vy = AT(n, 0x44, s16);
    p.vz = AT(n, 0x48, s16);
    Effect_DancerPoint(&p, &p, SIDE(roboz_gold_actor[0]));
    for (k = 0; k < 1; k++) {
        r.vx = rand() & 0xFFF;
        r.vy = rand() & 0xFFF;
        r.vz = 0;
        RotMatrixYXZ(&r, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        v.vy += p.vy;
        v.vx += p.vx;
        v.vz += p.vz;
        RoboZGold_ChargeAdd(&v);
    }
    RoboZGold_BoltsDraw();
    roboz_gold_timer[ch] += g_FrameStep;
    f = roboz_gold_frames[ch];
    if (roboz_gold_timer[ch] > (f >> 2) + (f >> 3)) {
        roboz_gold_state[ch] = 2;
        roboz_gold_timer[ch] = 0;
        for (k = 3; k >= 0; k--)
            roboz_gold_bolt[k].row = 0x80;
        n = NODE_N(NODES(roboz_gold_actor[0]), roboz_gold_hand_b);
        roboz_gold_ball.pos.vx = AT(n, 0x40, s16);
        roboz_gold_ball.pos.vy = AT(n, 0x44, s16);
        roboz_gold_ball.pos.vz = AT(n, 0x48, s16);
        Effect_DancerPoint(&roboz_gold_ball.pos, &roboz_gold_ball.pos, SIDE(roboz_gold_actor[0]));
    }
    return 1;
}

/* State 2: at 1/8 the throw: event 0x836 to him, the gathered charge flies off as debris, the ball goes up (300 a
 * frame), the bolts jump to their targets; sound 0x1B07. */
int RoboZGold_StateLaunch(u8 *a, int ch)
{
    Part *p;
    s32 k;

    RoboZGold_BoltsDraw();
    roboz_gold_timer[ch] += g_FrameStep;
    if (roboz_gold_timer[ch] > roboz_gold_frames[ch] >> 3) {
        roboz_gold_state[ch] = 3;
        roboz_gold_timer[ch] = 0;
        Actor_SendEvent(a, 0x836);
        for (k = 0, p = roboz_gold_part; k < 16; k++, p++) {
            if (p->on != 0 && p->kind == 2) {
                p->kind = 5;
                p->vel.vx = (rand() & 0xFF) - 0x7F;
                p->vel.vy = (rand() & 0xFF) - 0x7F;
                p->vel.vz = rand() & 0x7F;
            }
        }
        roboz_gold_ball.vel.vx = 0;
        roboz_gold_ball.vel.vy = 0;
        roboz_gold_ball.vel.vz = 300;
        for (k = 0; k < 4; k++)
            roboz_gold_bolt[k].pos = roboz_gold_bolt[k].to;
        Sfx_Play(SFX_THROW, -1, -1, -1);
    }
    return 1;
}

/* State 3: the ball flies (z speed + 0x25 a frame) with its trail; at 1/4 it turns toward a point 1000 behind the
 * opponent's head (ACT_NODE_A) and starts homing. */
int RoboZGold_StateThrow(u8 *a, int ch)
{
    u8 *t, *n;

    RoboZGold_BoltsDraw();
    roboz_gold_ball.vel.vz += 0x25;
    RoboZGold_BallAim(&roboz_gold_ball);
    roboz_gold_ball.pos.vx += roboz_gold_ball.vel.vx;
    roboz_gold_ball.pos.vy += roboz_gold_ball.vel.vy;
    roboz_gold_ball.pos.vz += roboz_gold_ball.vel.vz;
    RoboZGold_BallDraw(&roboz_gold_ball.pos, &roboz_gold_ball_scale, &roboz_gold_ball.rot);
    RoboZGold_TrailAdd(&roboz_gold_ball.pos, 0, 0, 0);
    roboz_gold_timer[ch] += g_FrameStep;
    t = roboz_gold_actor[2];
    if (roboz_gold_timer[ch] > roboz_gold_frames[ch] >> 2) {
        roboz_gold_state[ch] = 4;
        roboz_gold_timer[ch] = 0;
        n = NODE_N(NODES(t), t[ACT_NODE_A]);
        roboz_gold_ball.target.vx = AT(n, 0x40, s16);
        roboz_gold_ball.target.vy = AT(n, 0x44, s16);
        roboz_gold_ball.target.vz = -1000;
        Effect_DancerPoint(&roboz_gold_ball.target, &roboz_gold_ball.target, SIDE(t));
        roboz_gold_ball.vel.vx = 0;
        roboz_gold_ball.vel.vy = 0;
        roboz_gold_ball.vel.vz = 0;
        RoboZGold_Steer(&roboz_gold_ball.pos, &roboz_gold_ball.vel, &roboz_gold_ball.target, 0x96, 1, 1);
    }
    return 1;
}

/* State 4: the ball homes on the opponent's place (steering 9 / 0x25 / 0x25), kept above the floor; 1/8 later on. */
int RoboZGold_StateHome(u8 *a, int ch)
{
    roboz_gold_ball.target.vx = AT(roboz_gold_actor[2], ACT_POS_X, s16);
    roboz_gold_ball.target.vy = AT(roboz_gold_actor[2], ACT_POS_Y, s16);
    roboz_gold_ball.target.vz = AT(roboz_gold_actor[2], ACT_POS_Z, s16);
    RoboZGold_Steer(&roboz_gold_ball.pos, &roboz_gold_ball.vel, &roboz_gold_ball.target, 9, 0x25, 0x25);
    roboz_gold_ball.pos.vx += roboz_gold_ball.vel.vx;
    roboz_gold_ball.pos.vy += roboz_gold_ball.vel.vy;
    roboz_gold_ball.pos.vz += roboz_gold_ball.vel.vz;
    if (roboz_gold_ball.pos.vy < 0)
        roboz_gold_ball.pos.vy = 0;
    RoboZGold_BallAim(&roboz_gold_ball);
    RoboZGold_BallDraw(&roboz_gold_ball.pos, &roboz_gold_ball_scale, &roboz_gold_ball.rot);
    RoboZGold_TrailAdd(&roboz_gold_ball.pos, 0, 0, 0);
    RoboZGold_BoltsDraw();
    roboz_gold_timer[ch] += g_FrameStep;
    if (roboz_gold_timer[ch] > roboz_gold_frames[ch] >> 3) {
        roboz_gold_state[ch] = 5;
        roboz_gold_timer[ch] = 0;
    }
    return 1;
}

/* State 5: the ball eases onto the opponent (a quarter of the distance a frame); 1/8 later judged. */
int RoboZGold_StateLand(u8 *a, int ch)
{
    roboz_gold_ball.target.vx = AT(roboz_gold_actor[2], ACT_POS_X, s16);
    roboz_gold_ball.target.vy = AT(roboz_gold_actor[2], ACT_POS_Y, s16);
    roboz_gold_ball.target.vz = AT(roboz_gold_actor[2], ACT_POS_Z, s16);
    Effect_DancerPoint(&roboz_gold_ball.target, &roboz_gold_ball.target, SIDE(roboz_gold_actor[2]));
    RoboZGold_Approach(&roboz_gold_ball.pos, &roboz_gold_ball.target, 2);
    if (roboz_gold_ball.pos.vy < 0)
        roboz_gold_ball.pos.vy = 0;
    RoboZGold_BallAim(&roboz_gold_ball);
    RoboZGold_BallDraw(&roboz_gold_ball.pos, &roboz_gold_ball_scale, &roboz_gold_ball.rot);
    RoboZGold_TrailAdd(&roboz_gold_ball.pos, 0, 0, 0);
    RoboZGold_BoltsDraw();
    roboz_gold_timer[ch] += g_FrameStep;
    if (roboz_gold_timer[ch] > roboz_gold_frames[ch] >> 3) {
        roboz_gold_state[ch] = 6;
        roboz_gold_timer[ch] = 0;
    }
    return 1;
}

/* State 6: the judgement. Hit -> 9 (sound 0x1B08, the flash; stage 11's rider when the opponent is off its side);
 * counter -> 8 for one bar, the pairs swapped; miss -> 7. Returns 1 hit, 2 counter, 0 miss. */
int RoboZGold_StateJudge(u8 *a, int ch)
{
    RoboZGold_Approach(&roboz_gold_ball.pos, &roboz_gold_ball.target, 2);
    if (roboz_gold_ball.pos.vy < 0)
        roboz_gold_ball.pos.vy = 0;
    RoboZGold_BallAim(&roboz_gold_ball);
    RoboZGold_BallDraw(&roboz_gold_ball.pos, &roboz_gold_ball_scale, &roboz_gold_ball.rot);
    RoboZGold_TrailAdd(&roboz_gold_ball.pos, 0, 0, 0);
    if (MS(SIDE(roboz_gold_actor[2]), MS_HIT, u8) == 0) {
        if (MS(SIDE(a), MS_ATTACK_STATE, u8) == 2) {
            roboz_gold_state[ch] = 8;
            roboz_gold_timer[ch] = 0;
            roboz_gold_frames[ch] = MS(SIDE(a), MS_BAR_TIMER, s16);
            RoboZGold_SwapActors(roboz_gold_actor);
            return 2;
        }
        roboz_gold_state[ch] = 7;
        roboz_gold_timer[ch] = 0;
        return 0;
    }
    roboz_gold_state[ch] = 9;
    roboz_gold_timer[ch] = 0;
    Sfx_Play(SFX_HIT, -1, -1, -1);
    if (STAGE11 && SIDE(roboz_gold_actor[2]) != g_Stage11Side)
        roboz_gold_rider = 1;
    RoboZGold_BurstStart(&roboz_gold_ball.pos);
    return 1;
}

/* State 9 (hit): eight debris pieces burst from the ball each frame (x and z speeds -0x7F..0x80, y 0..0xFF up;
 * retail also turns an offset it never uses eight times); at half the request, 10. */
int RoboZGold_StateHit(u8 *a, int ch)
{
    SVECTOR v = robo_burst, r;
    MATRIX m = g_IdentityMatrix;
    s32 k, flag, x, y, z;

    for (k = 0; k < 8; k++) {
        r.vx = rand() & 0xFFF;
        r.vy = rand() & 0xFFF;
        r.vz = 0;
        RotMatrixYXZ(&r, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        v.vy += roboz_gold_ball.pos.vy;
        v.vx += roboz_gold_ball.pos.vx;
        v.vz += roboz_gold_ball.pos.vz;
        x = rand();
        y = rand();
        z = rand();
        RoboZGold_DebrisAdd(&roboz_gold_ball.pos, (x & 0xFF) - 0x7F, y & 0xFF, (z & 0xFF) - 0x7F, r.vz);
    }
    roboz_gold_timer[ch] += g_FrameStep;
    if (roboz_gold_timer[ch] > roboz_gold_frames[ch] >> 1) {
        roboz_gold_state[ch] = 10;
        roboz_gold_timer[ch] = 0;
    }
    return 1;
}

/* State 10: done: idle, event 0x835 to him. */
int RoboZGold_StateEnd(u8 *a, int ch)
{
    roboz_gold_state[ch] = 0;
    roboz_gold_timer[ch] = 0;
    Actor_SendEvent(a, 0x835);
    return 1;
}

/* State 7 (miss): at half the request, 10. */
int RoboZGold_StateMiss(u8 *a, int ch)
{
    roboz_gold_timer[ch] += g_FrameStep;
    if (roboz_gold_timer[ch] > roboz_gold_frames[ch] >> 1) {
        roboz_gold_state[ch] = 10;
        roboz_gold_timer[ch] = 0;
    }
    return 1;
}

/* State 8 (counter): the ball keeps landing for 16 frames, then after 5/8 of the bar is thrown again (3) at a
 * quarter of its speed; sound 0x1B07. */
int RoboZGold_StateCounter(u8 *a, int ch)
{
    s32 f;

    if (roboz_gold_timer[ch] < 0x10) {
        RoboZGold_Approach(&roboz_gold_ball.pos, &roboz_gold_ball.target, 2);
        if (roboz_gold_ball.pos.vy < 0)
            roboz_gold_ball.pos.vy = 0;
        RoboZGold_BallAim(&roboz_gold_ball);
        RoboZGold_BallDraw(&roboz_gold_ball.pos, &roboz_gold_ball_scale, &roboz_gold_ball.rot);
        RoboZGold_TrailAdd(&roboz_gold_ball.pos, 0, 0, 0);
    }
    roboz_gold_timer[ch] += g_FrameStep;
    f = roboz_gold_frames[ch];
    if (roboz_gold_timer[ch] > (f >> 2) + (f >> 3) * 2) {
        roboz_gold_state[ch] = 3;
        roboz_gold_timer[ch] = 0;
        roboz_gold_ball.vel.vx >>= 2;
        roboz_gold_ball.vel.vy >>= 2;
        roboz_gold_ball.vel.vz >>= 2;
        Sfx_Play(SFX_THROW, -1, -1, -1);
    }
    return 1;
}

/* +0x1344: a trail particle (kind 1) at pos in the first free of the 16; 0 if none. */
int RoboZGold_TrailAdd(SVECTOR *pos, s16 x, s16 y, s16 angle)
{
    Part *p;
    s32 k;

    for (k = 0; k < 16 && roboz_gold_part[k].on != 0; k++)
        ;
    if (k > 15)
        return 0;
    p = &roboz_gold_part[k];
    p->pos = *pos;
    p->on = 1;
    p->kind = 1;
    p->extra[0] = x;
    p->extra[1] = y;
    p->angle = angle;
    return 1;
}

/* +0x13D4: the four bolts at their starts round the opponent (0x200 / 0x340 out), palette row 0x40. */
int RoboZGold_BoltsInit(void)
{
    SVECTOR z;
    s32 k;

    memset(&z, 0, sizeof(z));
    for (k = 0; k < 4; k++) {
        roboz_gold_bolt[k].pos = z;
        roboz_gold_bolt[k].row = 0x40;
        roboz_gold_bolt[k].to.vx = 0;
        roboz_gold_bolt[k].to.vy = 0;
        roboz_gold_bolt[k].to.vz = 0;
    }
    roboz_gold_bolt[0].pos.vx += 0x200;
    roboz_gold_bolt[0].pos.vy += 0x340;
    roboz_gold_bolt[0].to.vy += 0x140;
    roboz_gold_bolt[1].pos.vx -= 0x340;
    roboz_gold_bolt[1].pos.vy += 0x340;
    roboz_gold_bolt[1].to.vx -= 0x140;
    roboz_gold_bolt[1].to.vy += 0x140;
    roboz_gold_bolt[2].pos.vx -= 0x340;
    roboz_gold_bolt[2].pos.vy -= 0x200;
    roboz_gold_bolt[2].to.vx -= 0x140;
    roboz_gold_bolt[3].pos.vx += 0x200;
    roboz_gold_bolt[3].pos.vy -= 0x200;
    return 1;
}

/* +0x14E0: a charge particle (kind 2, black) at pos. Retail searches for a free record without a bound and refuses
 * an index past 15. */
int RoboZGold_ChargeAdd(SVECTOR *pos)
{
    u8 *q = (u8 *)roboz_gold_part;
    Part *p;
    s32 k = 0;

    while (q[0x20] != 0) {
        k++;
        q += sizeof(Part);
    }
    if (k > 15)
        return 0;
    p = (Part *)q;
    p->pos = *pos;
    p->on = 1;
    p->kind = 2;
    p->r = 0;
    p->g = 0;
    p->b = 0;
    return 1;
}

/* +0x1560: a debris particle (kind 5, black) at pos with a velocity; the same unbounded search. */
int RoboZGold_DebrisAdd(SVECTOR *pos, s16 vx, s16 vy, s16 vz, s16 angle)
{
    u8 *q = (u8 *)roboz_gold_part;
    Part *p;
    s32 k = 0;

    while (q[0x20] != 0) {
        k++;
        q += sizeof(Part);
    }
    if (k > 15)
        return 0;
    p = (Part *)q;
    p->pos = *pos;
    p->kind = 5;
    p->on = 1;
    p->extra[0] = 0;
    p->extra[1] = 0;
    p->angle = angle;
    p->vel.vx = vx;
    p->vel.vy = vy;
    p->vel.vz = vz;
    p->r = 0;
    p->g = 0;
    p->b = 0;
    return 1;
}

/* +0x1608: the hit's flash at pos, from cell 0 and size 0. */
int RoboZGold_BurstStart(SVECTOR *pos)
{
    roboz_gold_burst.pos = *pos;
    roboz_gold_burst.size = 0;
    roboz_gold_burst.frame = 0;
    roboz_gold_burst.on = 1;
    return 1;
}

/* +0x164C: the trail: 64 x 64 sprites of record 1 (texels 0, 0), turned by their age, which grows by 0x100 a frame
 * to 0x1000. */
int RoboZGold_TrailDraw(void)
{
    Part *p = roboz_gold_part;
    s32 k;

    for (k = 15; k >= 0; k--, p++) {
        if (p->on != 0 && p->kind == 1) {
            RoboZGold_Sprite(0x40, 0x40, 0x40, &p->pos, 0, 0, AT(TEX, TEX1_CLUT, u16), 0x40, 0x40,
                             AT(TEX, TEX1_TPAGE, u16), 0x40, p->angle, 2, g_OrderingTable);
            p->angle += 0x100;
            if (p->angle > 0x1000)
                p->on = 0;
        }
    }
    return 1;
}

/* +0x1740: the four bolts round the opponent (between the pair of id 10 / 14), each a 0x140 square quad of record
 * 1 (texels 0x40, 0) closing on its target; once there, a second quad over it in a glow colour that cycles. */
int RoboZGold_BoltsDraw(void)
{
    SVECTOR c, p0, p1;
    MATRIX m;
    Bolt *b;
    s32 k;

    if (roboz_gold_actor[2][ACT_ID] == 10 || roboz_gold_actor[2][ACT_ID] == 14) {
        c.vx = (AT(roboz_gold_actor[2], ACT_POS_X, s32) + AT(roboz_gold_actor[3], ACT_POS_X, s32)) >> 1;
        c.vy = (AT(roboz_gold_actor[2], ACT_POS_Y, s32) + AT(roboz_gold_actor[3], ACT_POS_Y, s32)) >> 1;
        c.vz = (AT(roboz_gold_actor[2], ACT_POS_Z, s32) + AT(roboz_gold_actor[3], ACT_POS_Z, s32)) >> 1;
    } else {
        c.vx = AT(roboz_gold_actor[2], ACT_POS_X, s16);
        c.vy = AT(roboz_gold_actor[2], ACT_POS_Y, s16);
        c.vz = AT(roboz_gold_actor[2], ACT_POS_Z, s16);
    }
    Effect_DancerPoint(&c, &c, SIDE(roboz_gold_actor[2]));
    CompMatrix(&g_CameraView, (MATRIX *)(g_StageObject + 0x34), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (k = 0, b = roboz_gold_bolt; k < 4; k++, b++) {
        p0.vx = b->pos.vx + c.vx;
        p1.vx = p0.vx + 0x140;
        p0.vy = b->pos.vy + c.vy;
        p0.vz = b->pos.vz + c.vz;
        p1.vy = p0.vy - 0x140;
        p1.vz = p0.vz;
        RoboZGold_Quad(0x80, 0x80, 0x80, &p0, &p1, 0x40, 0, AT(TEX, TEX1_CLUT, u16) + b->row, 0x1F, 0x1F,
                       AT(TEX, TEX1_TPAGE, u16), 0, k, -150, g_OrderingTable);
        if (RoboZGold_Approach(&b->pos, &b->to, 2) == 0) {
            roboz_gold_glow[0] += 1;
            roboz_gold_glow[1] += 2;
            roboz_gold_glow[2] += 4;
            RoboZGold_Quad(roboz_gold_glow[0], roboz_gold_glow[1], roboz_gold_glow[2], &p0, &p1, 0x60, 0, AT(TEX, TEX1_CLUT, u16) + b->row,
                           0x1F, 0x20, AT(TEX, TEX1_TPAGE, u16), 0, k, -150, g_OrderingTable);
        }
    }
    return 1;
}

/* +0x1A38: the charge particles brighten (+0x1E a frame) and fly a quarter of the way to target (his hand) each
 * frame; within 3 they are gone. */
int RoboZGold_ChargeDraw(SVECTOR *target)
{
    Part *p = roboz_gold_part;
    s32 k, d;

    for (k = 15; k >= 0; k--, p++) {
        if (p->on != 0 && p->kind == 2) {
            RoboZGold_Sprite(p->r, p->g, p->b, &p->pos, 0x80, 0, AT(TEX, TEX1_CLUT, u16), 0x10, 0x18,
                             AT(TEX, TEX1_TPAGE, u16), 0x32, 0, 2, g_OrderingTable);
            p->r += 0x1E;
            p->g += 0x1E;
            p->b += 0x1E;
            d = RoboZGold_Approach(&p->pos, target, 2);
            if (d < 0)
                d = -d;
            if (d < 3)
                p->on = 0;
        }
    }
    return 1;
}

/* +0x1B5C: the debris fall (y speed - 10 a frame) and fade (-10); at the floor they are gone. */
int RoboZGold_DebrisDraw(void)
{
    Part *p = roboz_gold_part;
    s32 k;
    s16 vy;

    for (k = 15; k >= 0; k--, p++) {
        if (p->on != 0 && p->kind == 5) {
            RoboZGold_Sprite(p->r, p->g, p->b, &p->pos, 0x80, 0, AT(TEX, TEX1_CLUT, u16), 0x10, 0x18,
                             AT(TEX, TEX1_TPAGE, u16), 0x1E, p->angle, 2, g_OrderingTable);
            vy = p->vel.vy;
            p->r -= 10;
            p->g -= 10;
            p->b -= 10;
            p->vel.vy = vy - 10;
            p->pos.vx += p->vel.vx;
            p->pos.vy = p->pos.vy + vy - 10;
            p->pos.vz += p->vel.vz;
            if (p->pos.vy < 1)
                p->on = 0;
        }
    }
    return 1;
}

/* +0x1C94: the flash: 16 cells of record 1's page (record 2's CLUT, a row per cell), growing 0x14 a frame, a cell
 * a frame (the frame is a 16.16 word: any fraction moves to the next cell). */
int RoboZGold_BurstDraw(void)
{
    u32 fr;
    u16 k;

    if (roboz_gold_burst.on != 0) {
        k = roboz_gold_burst.frame >> 16;
        RoboZGold_Sprite(0x80, 0x80, 0x80, &roboz_gold_burst.pos, roboz_gold_burst_cell[k][0], roboz_gold_burst_cell[k][1],
                         AT(TEX, TEX2_CLUT, u16) + k * 0x40, roboz_gold_burst_cell[k][2], roboz_gold_burst_cell[k][3],
                         AT(TEX, TEX1_TPAGE, u16), roboz_gold_burst.size, 0, 2, g_OrderingTable);
        roboz_gold_burst.size += 0x14;
        fr = roboz_gold_burst.frame + 1;
        roboz_gold_burst.frame = fr;
        if ((fr & 0xFFFF) > 0) {
            fr = (fr & 0xFFFF0000) + 0x10000;
            roboz_gold_burst.frame = fr;
            if ((s32)fr >> 16 >= 16)
                roboz_gold_burst.on = 0;
        }
    }
    return 1;
}

/* +0x1DA8: the ball: the prop model at pos, turned by rot, scaled by scale x 4, lit by the opponent's lights, drawn
 * with the stage's view. */
int RoboZGold_BallDraw(SVECTOR *pos, SVECTOR *scale, SVECTOR *rot)
{
    MATRIX m = g_IdentityMatrix, save;
    VECTOR s;

    s.vx = scale->vx << 2;
    s.vy = scale->vy << 2;
    m.t[0] = pos->vx;
    m.t[1] = pos->vy;
    m.t[2] = pos->vz;
    s.vz = scale->vz << 2;
    RotMatrixYXZ(rot, &m);
    Copy32Bytes(&save, &g_CameraView);
    CompMatrix(&g_CameraView, (MATRIX *)(g_StageObject + 0x34), &g_CameraView);
    g_LightSource = (MATRIX *)(roboz_gold_actor[2] + 0x155C);
    SetColorMatrix((MATRIX *)(roboz_gold_actor[2] + 0x157C));
    SetBackColor(roboz_gold_actor[2][0x159C], roboz_gold_actor[2][0x159D], roboz_gold_actor[2][0x159E]);
    Object_BuildMatrices(PROP_NODES, &m, (s32 *)&s);
    ModelNode_DrawIfInFront(PROP_NODES);
    Copy32Bytes(&g_CameraView, &save);
    return 1;
}

/* +0x1EF8: the ball faces along its velocity (x from the climb, y from the heading), z a quarter turn. */
int RoboZGold_BallAim(Ball *b)
{
    s32 x = b->vel.vx, z = b->vel.vz;
    s16 y = b->vel.vy;
    s32 r = SquareRoot0(x * x + z * z);

    b->rot.vx = 0x400 - (s16)ratan2(y, r);
    b->rot.vy = -(s16)ratan2(z, x);
    b->rot.vz = 0x400;
    return 1;
}

/* +0x1F94: p moves 1 / 2^shift of the way to t; returns how far it moved (|dx| + |dy| + |dz|). */
int RoboZGold_Approach(SVECTOR *p, SVECTOR *t, u32 shift)
{
    s32 dx = (t->vx - p->vx) >> (shift & 0x1F);
    s32 dy = (t->vy - p->vy) >> (shift & 0x1F);
    s32 dz = (t->vz - p->vz) >> (shift & 0x1F);

    p->vy += dy;
    if (dy < 0)
        dy = -dy;
    p->vx += dx;
    if (dx < 0)
        dx = -dx;
    p->vz += dz;
    if (dz < 0)
        dz = -dz;
    return dx + dy + dz;
}

/* +0x2018: v speeds up by (ax, ay, az) toward t on each axis where p is not there yet. */
int RoboZGold_Steer(SVECTOR *p, SVECTOR *v, SVECTOR *t, s16 ax, s16 ay, s16 az)
{
    s32 dx = t->vx - p->vx, dy = t->vy - p->vy, dz = t->vz - p->vz;

    if (dx > 0)
        v->vx = ax + v->vx;
    if (dx < 0)
        v->vx = v->vx - ax;
    if (dy > 0)
        v->vy = ay + v->vy;
    if (dy < 0)
        v->vy = v->vy - ay;
    if (dz > 0)
        v->vz = az + v->vz;
    if (dz < 0)
        v->vz = v->vz - az;
    return 1;
}

/* +0x2484: a w x h texel quad between the world corners p0 and p1 (x and z from one, y from the other; `turn`
 * rotates which corner is first), linked otofs entries from its depth. */
int RoboZGold_Quad(u8 r, u8 g, u8 b, SVECTOR *p0, SVECTOR *p1, u8 u, u8 v, u16 clut, u8 w, u8 h, u16 tpage,
                   s32 semi, u32 turn, s32 otofs, u32 *ot)
{
    SVECTOR c[4];
    s16 xy[4][2];
    s32 depth, flag, otz;
    POLY_FT4 *p;

    c[turn & 3].vx = p0->vx;
    c[turn & 3].vy = p0->vy;
    c[turn & 3].vz = p0->vz;
    c[(turn + 1) & 3].vy = p0->vy;
    c[(turn + 1) & 3].vx = p1->vx;
    c[(turn + 1) & 3].vz = p1->vz;
    c[(turn + 3) & 3].vx = p0->vx;
    c[(turn + 3) & 3].vy = p1->vy;
    c[(turn + 3) & 3].vz = p0->vz;
    c[(turn + 2) & 3].vx = p1->vx;
    c[(turn + 2) & 3].vy = p1->vy;
    c[(turn + 2) & 3].vz = p1->vz;
    otz = RotTransPers4(&c[0], &c[1], &c[2], &c[3], xy[0], xy[1], xy[2], xy[3], &depth, &flag);
    if ((u32)(otz - 0x60) < 0x1000 && flag >= 0) {
        p = (POLY_FT4 *)g_PrimNext;
        g_PrimNext += sizeof(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->b0 = b;
        p->u0 = u;
        p->v0 = v;
        p->u1 = u + w;
        p->v1 = v;
        p->u2 = u;
        p->u3 = u + w;
        p->g0 = g;
        p->v2 = v + h;
        p->v3 = v + h;
        p->tpage = tpage;
        p->clut = clut;
        p->x0 = xy[0][0];
        p->y0 = xy[0][1];
        p->x1 = xy[1][0] + 1;
        p->y1 = xy[1][1];
        p->x2 = xy[3][0];
        p->y2 = xy[3][1];
        p->x3 = xy[2][0] + 1;
        p->y3 = xy[2][1];
        ADD_PRIM(ot + otz + otofs - 0x60, p);
    }
    return 1;
}

/* ---- his motions (hand codes 0x83E..0x85E) ---- */

/* Node d takes node s's transform (+0x28 word first, then the 40 bytes loaded from the model file). */
static inline void robo_node_copy(u8 *n, s32 d, s32 s)
{
    u32 *dw = (u32 *)NODE_N(n, d), *sw = (u32 *)NODE_N(n, s);
    s32 k;

    dw[10] = sw[10];
    for (k = 0; k < 10; k++)
        dw[k] = sw[k];
}

#define NODE_SCALE(n) AT(NODE_N(n, 12), 8, s32)   /* node 12's x / y / z scale words (+8, +0xC, +0x10) */

/* +0x273C (Setup): no motion; node 11 holds node 13 (his head) and node 24 is a copy of it; full size (none in
 * Dance View); smoke, sparks and rings off. */
void RoboZGold_MotionReset(u8 *a)
{
    u8 *n = NODES(a);
    s32 k;

    roboz_gold_motion_timer = 0;
    roboz_gold_spin = 0;
    roboz_gold_motion = 0;
    roboz_gold_shrink = 0x400;
    roboz_gold_swapped = 0;
    AT(NODE_N(n, 11), NODE_CHILD, u8 *) = NODE_N(n, 13);
    a[ACT_NODE_A] = 13;
    robo_node_copy(n, 24, 13);
    if (g_GameType == 4) {
        AT(NODE_N(n, 12), 8, s32) = 0;
        AT(NODE_N(n, 12), 0xC, s32) = 0;
        AT(NODE_N(n, 12), 0x10, s32) = 0;
    } else {
        AT(NODE_N(n, 12), 8, s32) = 0x1000;
        AT(NODE_N(n, 12), 0xC, s32) = 0x1000;
        AT(NODE_N(n, 12), 0x10, s32) = 0x1000;
    }
    for (k = 63; k >= 0; k--)
        roboz_gold_smoke[k].on = 0;
    for (k = 31; k >= 0; k--)
        roboz_gold_spark[k].on = 0;
    for (k = 15; k >= 0; k--)
        roboz_gold_ring[k].on = 0;
    roboz_gold_unused1be0 = 0;
}

/* +0x286C (Event, codes 0x83E..0x85E): 0x83E node 12 shrinks away (not in Dance View); 0x848 the rocket; 0x849 the
 * spin; on stage 11, on its side: 0x852 the sink, 0x85C..0x85E a ring at his feet / node C / node D. */
void RoboZGold_MotionEvent(u8 *a, int code)
{
    switch ((s16)(code - 0x83E)) {
    case 0:
        if (g_GameType == 4) {
            roboz_gold_motion = 0;
        } else {
            roboz_gold_motion = 0x14;
            roboz_gold_shrink = 0x400;
        }
        break;
    case 10:
        roboz_gold_motion = 1;
        roboz_gold_swapped = 0;
        roboz_gold_motion_timer = 0x30;
        break;
    case 11:
        roboz_gold_motion = 10;
        roboz_gold_spin = 0;
        break;
    case 20:
        if (ON_STAGE11_SIDE(a)) {
            roboz_gold_motion = 100;
            roboz_gold_motion_timer = 0x30;
        }
        break;
    case 30:
        if (ON_STAGE11_SIDE(a))
            RoboZGold_RingSpawn(a, 0);
        break;
    case 31:
        if (ON_STAGE11_SIDE(a))
            RoboZGold_RingSpawn(a, 1);
        break;
    case 32:
        if (ON_STAGE11_SIDE(a))
            RoboZGold_RingSpawn(a, 2);
        break;
    }
}

void RoboZGold_Shrink(u8 *a);
void RoboZGold_Spin(u8 *a);
void RoboZGold_Sink(u8 *a);
void RoboZGold_Rocket(u8 *a);
void RoboZGold_SmokeDraw(u8 *a);
void RoboZGold_SparksDraw(u8 *a);
void RoboZGold_RingsUpdate(void);

/* +0x2A34 (PrePose): the shrink, the spin or the sink. */
void RoboZGold_MotionUpdate(u8 *a)
{
    if (roboz_gold_motion == 0x14)
        RoboZGold_Shrink(a);
    else if (roboz_gold_motion == 10)
        RoboZGold_Spin(a);
    else if (roboz_gold_motion >= 100 && roboz_gold_motion <= 102)
        RoboZGold_Sink(a);
}

/* +0x2ABC (PostPose): the rocket's steps; with his view, smoke and sparks while he is shown (else the smoke off);
 * the rings. */
void RoboZGold_MotionDraw(u8 *a)
{
    MATRIX m;
    s32 k;

    RoboZGold_Rocket(a);
    CompMatrix(&g_CameraView, (MATRIX *)(a + ACT_MATRIX), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (ACTIVE(a)) {
        RoboZGold_SmokeDraw(a);
        RoboZGold_SparksDraw(a);
    } else {
        for (k = 63; k >= 0; k--)
            roboz_gold_smoke[k].on = 0;
    }
    RoboZGold_RingsUpdate();
}

/* +0x2B60: node 12's scale words follow sin(angle), the angle 0x400 -> 0x800 by 0x40 a frame: 0x1000 (full size) down
 * to 0 in 16 frames (sin of a quarter turn is 1, of a half turn 0). Which part node 12 is: Unknown. */
void RoboZGold_Shrink(u8 *a)
{
    u8 *n = NODES(a);
    s32 s;

    roboz_gold_shrink += g_FrameStep * 0x40;
    if ((s16)roboz_gold_shrink > 0x7FF) {
        roboz_gold_shrink = 0x800;
        roboz_gold_motion = 0;
    }
    s = g_SinTable[roboz_gold_shrink & 0xFFF];
    AT(NODE_N(n, 12), 8, s32) = s;
    AT(NODE_N(n, 12), 0xC, s32) = s;
    AT(NODE_N(n, 12), 0x10, s32) = s;
}

/* +0x2BD4: the spin: node 24's matrix turned about y, 0x100 a frame; past half a turn the head is put back on node
 * 11 (once); after two turns, done. */
void RoboZGold_Spin(u8 *a)
{
    u8 *n = NODES(a);
    u32 *d;
    const u32 *s;
    s32 k;

    roboz_gold_spin += g_FrameStep * 0x100;
    if ((s16)roboz_gold_spin > 0x800 && roboz_gold_swapped == 0) {
        AT(NODE_N(n, 11), NODE_CHILD, u8 *) = NODE_N(n, 13);
        *(MATRIX *)(NODE_N(n, 13) + NODE_WORLD) = *(MATRIX *)(NODE_N(n, 24) + NODE_WORLD);
        for (k = 0; k < 10; k++)
            ((u32 *)NODE_N(n, 13))[k] = ((u32 *)NODE_N(n, 24))[k];
        a[ACT_NODE_A] = 13;
        roboz_gold_swapped = 1;
    }
    if ((s16)roboz_gold_spin > 0x1FFF) {
        roboz_gold_spin = 0;
        roboz_gold_motion = 0;
    }
    d = AT(NODE_N(n, 13), NODE_LOCAL, u32 *);
    for (k = 0, s = (const u32 *)&g_IdentityMatrix; k < 5; k++)
        d[k] = s[k];
    RotMatrixY((s16)roboz_gold_spin, AT(NODE_N(n, 24), NODE_LOCAL, MATRIX *));
}

void RoboZGold_SparkAdd(u8 *a, u8 big);

/* +0x2D3C: the rocket. 1: sparks from the head node every 8th frame until the timer runs out; 2: smoke puffs every
 * other frame for 0x40 frames, then a burst of eight; 3: node 11 takes node 24 (the head flies off: ACT_NODE_A 24);
 * 4: 0x80 frames; in 4 and 5 smoke every 4th frame. */
void RoboZGold_Rocket(u8 *a)
{
    u8 *n = NODES(a);

    if (roboz_gold_motion == 2) {
        if ((g_FrameCount & 1) != 0 && ACTIVE(a))
            RoboZGold_SmokeAdd(a, 0, 1);
        if (roboz_gold_motion_timer < 1) {
            roboz_gold_motion++;
            roboz_gold_motion_timer = 0;
            if (ACTIVE(a))
                RoboZGold_SmokeAdd(a, 1, 8);
        } else {
            roboz_gold_motion_timer -= g_FrameStep;
        }
    } else if (roboz_gold_motion < 3) {
        if (roboz_gold_motion == 1) {
            roboz_gold_motion_timer -= g_FrameStep;
            if (roboz_gold_motion_timer < 1) {
                roboz_gold_motion_timer = 0x40;
                roboz_gold_motion = 2;
            }
            if ((g_FrameCount & 7) == 1 && ACTIVE(a)) {
                RoboZGold_SparkAdd(a, 0);
                RoboZGold_SparkAdd(a, 1);
            }
        }
    } else if (roboz_gold_motion == 3) {
        AT(NODE_N(n, 11), NODE_CHILD, u8 *) = NODE_N(n, 24);
        *(MATRIX *)(NODE_N(n, 24) + NODE_WORLD) = *(MATRIX *)(NODE_N(n, 13) + NODE_WORLD);
        a[ACT_NODE_A] = 24;
        roboz_gold_motion_timer = 0x80;
        roboz_gold_motion++;
    } else if (roboz_gold_motion == 4) {
        if (roboz_gold_motion_timer < 1) {
            roboz_gold_motion = 5;
            roboz_gold_motion_timer = 0;
        } else {
            roboz_gold_motion_timer -= g_FrameStep;
        }
    }
    if ((u8)(roboz_gold_motion - 4) < 2 && (g_FrameCount & 3) == 1 && ACTIVE(a))
        RoboZGold_SmokeAdd(a, 2, 2);
}

/* +0x2FD4: a spark at the head node (a little random), size from the stage; stage 11: wider on its side, smaller
 * off it. */
void RoboZGold_SparkAdd(u8 *a, u8 big)
{
    u8 *n = NODES(a), *hn;
    Spark *s = roboz_gold_spark;
    s32 k, y;

    for (k = 0; k < 32; k++, s++) {
        if (s->on != 0)
            continue;
        s->on = 1;
        s->life = 0x80;
        s->frame = rand() & 3;
        s->big = big;
        s->size = STAGE_SIZE >> 2;
        hn = NODE_N(n, a[ACT_NODE_A]);
        s->x = AT(hn, 0x40, s32) + ((0x4000 - rand()) >> 7);
        s->y = AT(hn, 0x44, s32) + (rand() >> 8);
        s->z = AT(hn, 0x48, s32);
        if (!STAGE11)
            return;
        if (SIDE(a) == g_Stage11Side) {
            s->x = AT(NODE_N(n, a[ACT_NODE_A]), 0x40, s32) + ((0x4000 - rand()) >> 6);
            y = AT(NODE_N(n, a[ACT_NODE_A]), 0x44, s32) + (rand() >> 7);
        } else {
            s->size = ((STAGE_SIZE << 6) >> 8) / 14;
            s->x = AT(NODE_N(n, a[ACT_NODE_A]), 0x40, s32) + ((0x4000 - rand()) >> 9);
            y = AT(NODE_N(n, a[ACT_NODE_A]), 0x44, s32) + (rand() >> 10);
        }
        s->y = y;
        return;
    }
}

/* +0x3244 (final_link/robo_z_gold_3244.c): the sparks: four frames of 16 x 16 (or 32 x 32) from record 2's texels,
 * fading 4 a frame, 30 ordering-table entries nearer the front. */
void RoboZGold_SparksDraw(u8 *a)
{
    u8 *t = CharTexSlots[SIDE(a)][ROBO_ID];
    Spark *p = roboz_gold_spark;
    s32 i, u, v, size;
    SVECTOR pos;

    for (i = 31; i >= 0; i--, p++) {
        if (p->on != 1)
            continue;
        if (++p->frame >= 4)
            p->frame = 0;
        p->life -= g_FrameStep * 4;
        if (p->life <= 0) {
            p->life = 0;
            p->on = 0;
        }
        if (p->big) {
            v = 0x18;
            size = 0x20;
            u = p->frame << 5;
        } else {
            v = 8;
            size = 0x10;
            u = p->frame << 4;
        }
        pos.vx = p->x;
        pos.vy = p->y;
        pos.vz = p->z;
        Sprite3D_DrawFT4(p->life, p->life, p->life, &pos, u + t[TEX2_U], v + t[TEX2_V], AT(t, 0x14, u16) + 0x2C0,
                         size, size, AT(t, TEX2_TPAGE, u16), p->size, 2, g_OrderingTable - 30);
    }
}

/* +0x33E8: up to `count` puffs of a kind in free records: 0 at the head node (still), 1 / 2 from the head node up
 * half the stage's size, flung along a random direction (stage 11: harder on its side, softer off it), 3 round the
 * body (node 0), 4 on the floor round his feet; sized from the stage (smaller off stage 11's side). */
void RoboZGold_SmokeAdd(u8 *a, u8 kind, s8 count)
{
    VECTOR up = robo_up;
    SVECTOR r;
    MATRIX m;
    u8 *n = NODES(a);
    Smoke *s;
    s32 k, spd, big, h;
    u8 added = 0;

    for (k = 0; k < 64; k++) {
        s = &roboz_gold_smoke[k];
        if (s->on != 0)
            continue;
        spd = 0;
        big = 0x60;
        s->on = 1;
        s->life = 0x80;
        s->cell = 0;
        s->age = 0;
        s->kind = kind;
        switch (kind) {
        case 0:
            s->pos.vx = AT(NODE_N(n, a[ACT_NODE_A]), 0x40, s32) + ((0x4000 - rand()) >> 7);
            s->pos.vy = AT(NODE_N(n, a[ACT_NODE_A]), 0x44, s32) + (rand() >> 7);
            s->pos.vz = AT(NODE_N(n, a[ACT_NODE_A]), 0x48, s32);
            spd = 0;
            if (STAGE11) {
                if (SIDE(a) == g_Stage11Side) {
                    s->pos.vx = AT(NODE_N(n, a[ACT_NODE_A]), 0x40, s32) + ((0x4000 - rand()) >> 6);
                    h = AT(NODE_N(n, a[ACT_NODE_A]), 0x44, s32) + (rand() >> 7);
                } else {
                    s->pos.vx = AT(NODE_N(n, a[ACT_NODE_A]), 0x40, s32) + ((0x4000 - rand()) >> 9);
                    h = AT(NODE_N(n, a[ACT_NODE_A]), 0x44, s32) + (rand() >> 10);
                }
                s->pos.vy = h;
            }
            break;
        case 1:
            h = STAGE_SIZE >> 1;
            spd = (rand() >> 10) + 0x40;
            if (STAGE11) {
                if (SIDE(a) == g_Stage11Side)
                    goto near_side;
                goto far_side;
            }
            goto place;
        case 2:
            big = 0x40;
            s->cell = 8;
            h = STAGE_SIZE >> 1;
            spd = (rand() >> 11) + 0x20;
            if (STAGE11) {
                if (SIDE(a) != g_Stage11Side)
                    goto far_side;
near_side:
                spd = (rand() >> 9) + 100;
            }
            goto place;
far_side:
            h = (s16)(((STAGE_SIZE << 7) >> 8) / 14);
            spd = (rand() & 7) + 4;
place:
            s->pos.vx = AT(NODE_N(n, a[ACT_NODE_A]), 0x40, s32);
            s->pos.vy = AT(NODE_N(n, a[ACT_NODE_A]), 0x44, s32) + h;
            s->pos.vz = AT(NODE_N(n, a[ACT_NODE_A]), 0x48, s32);
            break;
        case 3:
            big = 0x80;
            s->pos.vx = AT(n, 0x40, s32) + ((0x4000 - rand()) >> 5);
            s->pos.vy = AT(n, 0x44, s32) + ((0x4000 - rand()) >> 5);
            spd = 0;
            s->pos.vz = AT(n, 0x48, s32);
            break;
        case 4:
            big = 0x60;
            s->pos.vx = AT(a, ACT_POS_X, s32) + ((0x4000 - rand()) >> 5);
            s->pos.vy = (rand() & 0x1F) + 0x214;
            spd = 0;
            s->pos.vz = AT(a, ACT_POS_Z, s32);
            break;
        }
        r.vx = (0x4000 - rand()) >> 6;
        r.vy = (0x4000 - rand()) >> 6;
        r.vz = (0x4000 - rand()) >> 6;
        RotMatrix(&r, &m);
        ApplyMatrixLV(&m, &up, &s->vel);
        s->vel.vx *= spd;
        s->vel.vy *= spd;
        s->vel.vz *= spd;
        s->size = (u32)(big * STAGE_SIZE) >> 8;
        if (STAGE11 && SIDE(a) != g_Stage11Side)
            s->size = ((big * STAGE_SIZE) >> 8) / 14;
        added++;
        if (added >= count)
            return;
    }
}

/* +0x39DC: the puffs drift (velocity / 4096, slowing to 3/4 a frame) and age through the cells (rocket smoke from
 * cell 8, fading twice as fast); sparks and young puffs draw with the effect record's CLUT rows, old ones dimmer
 * with the second record's row 11; stage 11's and the floor's sit nearer the front. */
void RoboZGold_SmokeDraw(u8 *a)
{
    SVECTOR p;
    Smoke *s = roboz_gold_smoke;
    u8 *tex;
    s32 k, semi, otofs, row, step, c;
    s16 age;

    for (k = 63; k >= 0; k--, s++) {
        if (s->on == 1 && g_PauseFlag == 0) {
            s->pos.vx += s->vel.vx >> 12;
            s->pos.vy += s->vel.vy >> 12;
            s->pos.vz += s->vel.vz >> 12;
            s->vel.vx = s->vel.vx * 3 >> 2;
            s->vel.vz = s->vel.vz * 3 >> 2;
            step = g_FrameStep;
            s->vel.vy = s->vel.vy * 3 >> 2;
            s->age += step;
            age = s->age >> 2;
            if (s->kind == 1) {
                s->cell = age + 8;
                s->life -= (s16)g_FrameStep * 2;
            } else {
                s->cell = age;
                s->life -= step;
            }
            if (s->cell > 15)
                s->cell = 15;
            if (s->life < 1) {
                s->life = 0;
                s->on = 0;
            }
        }
        p.vx = s->pos.vx;
        p.vy = s->pos.vy;
        p.vz = s->pos.vz;
        if (s->on == 1) {
            if (s->kind == 2 || s->kind == 4) {
                tex = FX_TEX_B;
                semi = 2;
                row = 11;
            } else {
                tex = FX_TEX;
                if (s->kind == 3 || s->life > 0x5F) {
                    semi = 2;
                    row = (s8)s->cell;
                } else {
                    tex = FX_TEX_B;
                    semi = 3;
                    row = 11;
                }
            }
            otofs = -30;
            if (s->kind == 4)
                otofs = -300;
            else if (s->kind == 0 && STAGE11) {
                otofs = -8;
                if (SIDE(a) == g_Stage11Side)
                    otofs = -100;
            }
            c = s->cell;
            Sprite3D_DrawFT4(s->life, s->life, s->life, &p, FX_TEX[0xE] + roboz_gold_smoke_cell[c][0],
                             FX_TEX[0xF] + roboz_gold_smoke_cell[c][1], AT(tex, 0x14, s16) + row * 0x40, roboz_gold_smoke_cell[c][2],
                             roboz_gold_smoke_cell[c][3], AT(FX_TEX, 0x16, u16), s->size, semi, g_OrderingTable + otofs);
        }
    }
}

/* +0x3D04: the sink (stage 11): 100 waits; 101 rings at his feet every 8th frame while he is above 0x100, floor
 * smoke every other frame, he sinks 3 a frame shaking sideways (12 a frame) until 0xA00 down, then hidden (102);
 * body smoke every 4th frame while above 0x200. */
void RoboZGold_Sink(u8 *a)
{
    s32 v;

    if (roboz_gold_motion == 100) {
        if (roboz_gold_motion_timer < 1) {
            roboz_gold_motion = 101;
            roboz_gold_motion_timer = 0;
        } else {
            roboz_gold_motion_timer -= g_FrameStep;
        }
    } else if (roboz_gold_motion == 101) {
        if ((g_FrameCount & 7) == 1 && AT(a, ACT_POS_Y, s32) > 0x100)
            RoboZGold_RingSpawn(a, 0);
        if ((g_FrameCount & 1) != 0)
            RoboZGold_SmokeAdd(a, 4, 1);
        v = AT(a, ACT_LIFT, s32) - g_FrameStep * 3;
        AT(a, ACT_LIFT, s32) = v;
        if (v < -0x9FF) {
            AT(a, ACT_LIFT, s32) = -0xA00;
            a[0] = 0;
            roboz_gold_motion++;
        }
        if ((g_FrameCount & 1) == 0)
            AT(a, 0x14B8, s32) += g_FrameStep * -12;
        else
            AT(a, 0x14B8, s32) += g_FrameStep * 12;
    }
    if ((g_FrameCount & 3) == 1 && AT(a, ACT_POS_Y, s32) > 0x200)
        RoboZGold_SmokeAdd(a, 3, 1);
}

/* +0x3EB0: a ring in the first free of 16: kind 0 at his feet (wide), 1 / 2 at nodes C / D; eight points on each
 * edge at a random start angle; it rises from y 500. */
void RoboZGold_RingSpawn(u8 *a, u8 kind)
{
    Ring *r;
    s32 k, j, i;
    u32 inner = 0;
    s16 sn, cs;

    for (k = 0;; k++) {
        if (roboz_gold_ring[k].on == 0)
            break;
        if (k + 1 > 15)
            return;
    }
    r = &roboz_gold_ring[k];
    r->on = 1;
    if (kind == 1 || kind == 2) {
        i = kind == 1 ? a[ACT_NODE_C] : a[ACT_NODE_D];
        r->pos.vy = 500;
        r->pos.vx = AT(NODE_N(NODES(a), i), 0x40, s16);
        r->pos.vz = AT(NODE_N(NODES(a), kind == 1 ? a[ACT_NODE_C] : a[ACT_NODE_D]), 0x48, s16);
        r->radius = (rand() & 0xFF) + 0x180;
        inner = (rand() & 0x7F) | 0x100;
        r->height_max = (rand() & 0xFF) + 0x100;
        r->unused8c = (rand() & 0x1F) + 0x30;
    } else if (kind == 0) {
        r->pos.vy = 500;
        r->pos.vx = AT(a, ACT_POS_X, s16);
        r->pos.vz = AT(a, ACT_POS_Z, s16);
        r->radius = (rand() & 0x1FF) + 0x200;
        inner = (rand() & 0x7F) | 0x180;
        r->height_max = (rand() & 0x1FF) + 0x200;
        r->unused8c = (rand() & 0x1F) + 0x18;
    }
    r->t = 0;
    r->angle = rand() & 0x1FF;
    r->grow = (rand() & 7) + 8;
    for (j = 0; j < 8; j++) {
        i = (s16)(r->angle + j * 0x200);
        sn = g_SinTable[i];
        cs = g_SinTable[i + 0x400];
        r->pt[j].vy = 0;
        r->pt[j].vx = sn * r->radius >> 12;
        r->pt[j + 8].vy = 0;
        r->pt[j + 8].vx = (s32)(sn * inner) >> 12;
        r->pt[j + 8].vz = (s32)(cs * inner) >> 12;
        r->pt[j].vz = cs * r->radius >> 12;
    }
    r->bright = 0;
}

/* +0x4148: each ring rises and falls (t + 0x20 a frame to 0x800; its height and brightness follow sin t); past the
 * top its upper edge widens; drawn. */
void RoboZGold_RingsUpdate(void)
{
    Ring *r;
    s32 k, j, i, t;
    s16 sn;

    for (k = 0; k < 16; k++) {
        r = &roboz_gold_ring[k];
        if (r->on != 1)
            continue;
        t = r->t + g_FrameStep * 0x20;
        r->t = t;
        if ((s16)t > 0x7FF) {
            r->t = 0;
            r->on = 0;
        }
        sn = g_SinTable[r->t & 0xFFF];
        r->bright = sn >> 5;
        r->height = sn * r->height_max >> 12;
        if ((s16)r->t > 0x400) {
            r->radius += r->grow * (s16)g_FrameStep;
            for (j = 0; j < 8; j++) {
                i = (s16)(r->angle + j * 0x200);
                r->pt[j].vx = g_SinTable[i] * r->radius >> 12;
                r->pt[j].vz = g_SinTable[i + 0x400] * r->radius >> 12;
            }
        }
        RoboZGold_RingDraw(r, g_OrderingTable);
    }
}

/* +0x42F0: a ring as eight additive bands between its edges (the upper edge `height` up), each facing the camera
 * (screen-space cross product) and inside the ordering table; texels of the executable's record at 80055E44. */
void RoboZGold_RingDraw(Ring *r, u32 *ot)
{
    SVECTOR v[16];
    s16 xy[16][2];
    s32 z[16], k, zz;
    VECTOR e1, e2, nrm;
    POLY_FT4 *p;
    u8 u;

    for (k = 0; k < 16; k++) {
        v[k].vx = r->pos.vx + r->pt[k].vx;
        v[k].vz = r->pos.vz + r->pt[k].vz;
        v[k].vy = k < 8 ? r->pos.vy + r->height : r->pos.vy;
    }
    PointList_Project(v, xy, z, 16);
    for (k = 0; k < 8; k++) {
        if (k == 7) {
            e1.vx = xy[0][0] - xy[7][0];
            e1.vy = xy[0][1] - xy[7][1];
            zz = z[7] + z[8];
            e2.vx = xy[8][0] - xy[7][0];
            e2.vy = xy[8][1] - xy[7][1];
        } else {
            e1.vx = xy[k + 1][0] - xy[k][0];
            e1.vy = xy[k + 1][1] - xy[k][1];
            zz = z[k] + z[k + 9];
            e2.vx = xy[k + 8][0] - xy[k][0];
            e2.vy = xy[k + 8][1] - xy[k][1];
        }
        e1.vz = 0;
        e2.vz = 0;
        OuterProduct0(&e1, &e2, &nrm);
        if ((u32)((zz >> 3) - 0x60) < 0x1000 && nrm.vz > 0) {
            p = (POLY_FT4 *)g_PrimNext;
            g_PrimNext += sizeof(POLY_FT4);
            SetPolyFT4(p);
            SetSemiTrans(p, 1);
            p->r0 = r->bright;
            p->g0 = r->bright;
            p->b0 = r->bright;
            u = RING_TEX[0xE] + (k & 1) * 0x60;
            p->u2 = p->u0 = u;
            p->v1 = p->v0 = RING_TEX[0xF] - 0x68;
            p->clut = AT(RING_TEX, 0x14, u16) + 0xC0;
            p->u3 = p->u1 = RING_TEX[0xE] + (k & 1) * 0x60 + 0x5F;
            p->tpage = AT(RING_TEX, 0x16, u16);
            p->v3 = p->v2 = RING_TEX[0xF] - 9;
            if (k == 7) {
                p->x0 = xy[7][0];
                p->y0 = xy[7][1];
                p->x1 = xy[0][0];
                p->y1 = xy[0][1];
                p->x2 = xy[15][0];
                p->y2 = xy[15][1];
                p->x3 = xy[8][0];
                p->y3 = xy[8][1];
            } else {
                p->x0 = xy[k][0];
                p->y0 = xy[k][1];
                p->x1 = xy[k + 1][0];
                p->y1 = xy[k + 1][1];
                p->x2 = xy[k + 8][0];
                p->y2 = xy[k + 8][1];
                p->x3 = xy[k + 9][0];
                p->y3 = xy[k + 9][1];
            }
            ADD_PRIM(ot + (zz >> 3) - 0x128, p);
        }
    }
}

/* ---- setup, events ---- */

/* +0x4698 (g_CharSetup[side][11]): track map, root list, special nodes (head 13, hand slot 1 node 8, feet 7 / 5). */
void RoboZGold_NodeMap(u8 *a)
{
    static const u8 track_at[19] = {0, 9, 10, 1, 2, 3, 4, 5, 6, 7, 8, 11, 13, 14, 15, 16, 17, 18, 19};
    static const u8 track[19] = {0, 9, 10, 1, 2, 3, 4, 5, 6, 7, 8, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 0x12};
    static const u8 root[15] = {0, 1, 2, 3, 4, 6, 8, 0x11, 0xE, 0xB, 0xC, 0xF, 0x10, 0x12, 0x13};
    s32 k;

    for (k = 0; k < 19; k++)
        a[ACT_TRACK_MAP + track_at[k]] = track[k];
    for (k = 0; k < 15; k++)
        a[ACT_ROOT_LIST + k] = root[k];
    a[ACT_NODE_D] = 5;
    a[ACT_NODE_C] = 7;
    a[ACT_NODE_A] = 13;
    a[ACT_NODE_B] = 8;
}

/* +0x47B0 (g_ActorEventHandlers[side][11]): 0 reset (1, 4, 0x835); 1..3 arm A (node 15) holds node 16 / 20 / 22
 * (root list entry 12), 4..6 arm B (node 18) holds node 19 / 21 / 23 (entry 14); 0x834 camera shake 0x18 frames;
 * 0x835 / 0x836 nodes 19, 21, 23 (+0xA0 = 1) and 39 (+0xA0 = 4) set / cleared; the motion codes; vibration hooks. */
void RoboZGold_Event(u8 *a, u32 code)
{
    u8 *n = NODES(a);

    switch (code) {
    case 0:
        RoboZGold_Event(a, 1);
        RoboZGold_Event(a, 4);
        RoboZGold_Event(a, 0x835);
        break;
    case 1:
    case 2:
    case 3:
        roboz_gold_hand_a = code == 1 ? 16 : code == 2 ? 20 : 22;
        AT(NODE_N(n, 15), NODE_CHILD, u8 *) = NODE_N(n, roboz_gold_hand_a);
        a[ACT_ROOT_LIST + 12] = roboz_gold_hand_a;
        break;
    case 4:
    case 5:
    case 6:
        roboz_gold_hand_b = code == 4 ? 19 : code == 5 ? 21 : 23;
        AT(NODE_N(n, 18), NODE_CHILD, u8 *) = NODE_N(n, roboz_gold_hand_b);
        a[ACT_ROOT_LIST + 14] = roboz_gold_hand_b;
        break;
    case 0x385:
        if (a[ACT_CPU] == 0 && (u32)(g_GameType - 1) < 2)
            Dancer_StartVibration(a);
        break;
    case 0x386:
        if (a[ACT_CPU] == 0 && (u32)(g_GameType - 1) < 2)
            GameFlow_Stub76D4(a);
        break;
    case 0x387:
        if (a[ACT_CPU] == 0 && (u32)(g_GameType - 1) < 2)
            GameFlow_Stub76DC(a);
        break;
    case 0x834:
        g_CameraShake = 0x18;
        break;
    case 0x835:
        AT(NODE_N(n, 19), 0xA0, s32) = 1;
        AT(NODE_N(n, 21), 0xA0, s32) = 1;
        AT(NODE_N(n, 23), 0xA0, s32) = 1;
        AT(NODE_N(n, 39), 0xA0, s32) = 4;
        break;
    case 0x836:
        AT(NODE_N(n, 19), 0xA0, s32) = 0;
        AT(NODE_N(n, 21), 0xA0, s32) = 0;
        AT(NODE_N(n, 23), 0xA0, s32) = 0;
        AT(NODE_N(n, 39), 0xA0, s32) = 0;
        break;
    case 0x83E:
    case 0x848:
    case 0x849:
    case 0x852:
    case 0x85C:
    case 0x85D:
    case 0x85E:
        RoboZGold_MotionEvent(a, (s16)code);
        break;
    }
}

/* +0x4A48 (g_CharAttackEventTable[side][11]): the attack clip's event starts a channel. */
void RoboZGold_AttackEvent(u8 *a, int value, int frames)
{
    RoboZGold_AttackStart(a, frames);
}

/* +0x4A70 (g_CharPrePoseTable[side][11]): his motions. */
void RoboZGold_PrePose(u8 *a)
{
    RoboZGold_MotionUpdate(a);
}

/* +0x4A90 (g_CharPostPoseTable[side][11]): the attack, then the motions' effects. */
void RoboZGold_PostPose(u8 *a)
{
    RoboZGold_AttackUpdate(a);
    RoboZGold_MotionDraw(a);
}

/* +0x4ABC (g_CharInit[side][11]): hand shapes 20 / 22 copy 16, 21 / 23 copy 19; Event 0, AttackReset,
 * MotionReset. */
void RoboZGold_Setup(u8 *a)
{
    u8 *n = NODES(a);

    robo_node_copy(n, 20, 16);
    robo_node_copy(n, 21, 19);
    robo_node_copy(n, 22, 16);
    robo_node_copy(n, 23, 19);
    RoboZGold_Event(a, 0);
    RoboZGold_AttackReset(a);
    RoboZGold_MotionReset(a);
}
