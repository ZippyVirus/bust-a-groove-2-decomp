/* tsutomu_stage.h -- shared declarations of BAG2 Tsutomu's stage overlay (BUST2.BIN entry 244 item 0: DBI_ body 0x722A
 * bytes at 801DB1B8). The stage record, the packets and the executable's routines are shared with Shorty's stage. */
#ifndef TSUTOMU_STAGE_H
#define TSUTOMU_STAGE_H

#include "../shorty/shorty_stage.h"
#include "../../character_overlays_retail/shared/copy_rotation.h"

typedef struct { u8 r, g, b, cd; } CVECTOR;          /* PsyQ */
typedef struct { s16 vx, vy; } DVECTOR;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 r1, g1, b1, p1; s16 x1, y1; } LINE_G2;
typedef struct { u32 tag, code[1]; } DR_TPAGE;

extern u32 g_MatchFrameCount;               /* 8006EE80 */
extern s8 g_HypeLevel;                      /* 8005FB70 */
extern s32 g_CameraPos[3];                  /* 8005E538 the camera's place */

extern TimSprite g_TsutomuSheets[];         /* 80054FA4 the stage's texture sheets (TIM table rows) */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);                         /* 8004633C */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *r);        /* 80045D7C */
void RotTransSV(SVECTOR *in, SVECTOR *out, s32 *flag);            /* 80047BAC */
void SetLineG2(LINE_G2 *p);                                       /* 8004AF2C */
void *memset(void *p, s32 value, s32 bytes);                      /* 8004B5CC */
void Sprite3D_DrawFT4Rotated(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002E580 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot);

/* This stage's vector macros end in VEC_SET: sums are formed from the vector itself and stored through its address. */
#define VEC_ADD(type, v, x, y, z) VEC_SET(type, &(v), (v).vx + (x), (v).vy + (y), (v).vz + (z))
#define VEC_SUB(type, v, x, y, z) VEC_SET(type, &(v), (v).vx - (x), (v).vy - (y), (v).vz - (z))
#define MAT_PLACE(mat, x, y, z) { MATRIX *mat_ = (mat); mat_->t[0] = (x); mat_->t[1] = (y); mat_->t[2] = (z); }
#define MAT_MOVE(mat, x, y, z) MAT_PLACE(&(mat), (mat).t[0] + (x), (mat).t[1] + (y), (mat).t[2] + (z))

/* An effect runs as a list of steps: `state` picks the routine of this frame, `time` is what the step counts. */
typedef struct { s32 state, time; } TsutomuEffect;

/* a command of the script that moves object 4 (tsutomu_mover.c) */
typedef struct {                /* 0x14 bytes */
    s32 op;                     /* +0x00 */
    s32 time;                   /* +0x04 the frame it starts in */
    s32 length;                 /* +0x08 frames */
    SVECTOR v;                  /* +0x0C pad: a duration as a power of two */
} TsutomuCommand;

/* the state of the thing a script moves */
typedef struct {                /* 0x68 bytes */
    s32 time;                   /* +0x00 */
    s32 next;                   /* +0x04 the command that comes next */
    MATRIX m;                   /* +0x08 its rotation and place */
    SVECTOR vel;                /* +0x28 */
    SVECTOR rot;                /* +0x30 */
    SVECTOR spin;               /* +0x38 */
    SVECTOR way;                /* +0x40 what is left of a glide */
    SVECTOR force;              /* +0x48 */
    SVECTOR drag;               /* +0x50 */
    TsutomuCommand *forceBy;    /* +0x58 the commands that are still at work, or the empty one */
    TsutomuCommand *glideBy;    /* +0x5C */
    TsutomuCommand *dragBy;     /* +0x60 */
    TsutomuCommand *spinBy;     /* +0x64 */
} TsutomuMover;

/* a spark; its age / 2 chooses the picture (g_TsutomuSparkRects) */
typedef struct {                /* 0x18 bytes */
    SVECTOR pos, vel;
    s16 age;                    /* +0x10 */
    s16 semi;                   /* +0x12 how it mixes with what is behind it, as in Sprite3D_Draw */
    s16 on;                     /* +0x14 */
    s16 unused16;
} TsutomuSpark;

/* a thing the guns shot down */
typedef struct {                /* 0x28 bytes */
    SVECTOR pos, vel;
    u8 unused10[0x14];
    u32 flags;                  /* +0x24 bit 3: in use */
} TsutomuFlyer;

/* the sheet of water under the platform: 8 x 6 points and, for each display buffer, the packets between them */
typedef struct {                /* 0xC70 bytes */
    SVECTOR point[6][8];
    POLY_FT4 quad[2][5][7];     /* +0x180 */
} TsutomuMesh;

/* a dot of the firework */
typedef struct { SVECTOR pos, vel; } TsutomuDot;

/* the dragon: seven objects that hang on each other. Each link takes its angles from an older entry of the list. */
typedef struct TsutomuLink {    /* 0x14 bytes */
    s16 object;                 /* +0x00 6..12 */
    s16 gap;                    /* +0x02 distance to the link before */
    StageNode *node;            /* +0x04 28..34 */
    SVECTOR *angle;             /* +0x08 */
    struct TsutomuLink *before; /* +0x0C 0 for the head */
    struct TsutomuLink *behind; /* +0x10 0 for the tail */
} TsutomuLink;
typedef struct {                /* 0x1098 bytes */
    s32 unused00;
    SVECTOR head;               /* +0x04 its place in the world */
    TsutomuLink link[7];        /* +0x0C */
    SVECTOR angle[512];         /* +0x98 [0] this frame's, then one frame older each */
} TsutomuChain;

extern TsutomuCommand g_TsutomuNoCommand;   /* 801E23E4 */
extern TsutomuMesh *g_TsutomuMesh;          /* 801E23F8 */
extern TsutomuSpark g_TsutomuSparks[64];    /* 801E2C04 */
extern SVECTOR g_TsutomuFloat;              /* 801E320C the platform: height, turn, lift, and the idle sway's phase */
extern s32 g_TsutomuWindTime;               /* 801E3214 frames until the paper snow's wind turns */
extern s32 g_TsutomuWindKind;               /* 801E3218 0..4 */
extern TsutomuEffect g_TsutomuGuns;         /* 801E321C the three guns come out of the wall */
extern TsutomuEffect g_TsutomuFirework;     /* 801E3224 */
extern TsutomuEffect g_TsutomuDragon;       /* 801E322C */
extern TsutomuEffect g_TsutomuShots[3];     /* 801E3234 one shot of each gun */
extern u32 g_TsutomuFlags;                  /* 801E324C which effects run (TS_*) */
extern TsutomuDot g_TsutomuDots[65];        /* 801E3254 [0] the rocket, then its 64 dots */
extern TsutomuFlyer g_TsutomuFlyers[8];     /* 801E3664 */
extern MATRIX g_TsutomuGunTurn[3];          /* 801E37A4 from each gun to its target */
extern TsutomuChain g_TsutomuChain;         /* 801E3804 */
extern TsutomuEffect g_TsutomuJump;         /* 801E489C */
extern TsutomuMover g_TsutomuJumper;        /* 801E48A4 */
extern TsutomuEffect g_TsutomuBolts;        /* 801E490C */
extern s8 g_TsutomuShotLoud;                /* 801E4914 how the next shot sounds: 0x7F, lower, or not at all (-1) */
extern TsutomuCommand g_TsutomuJumpScript[]; /* 801E1E78 */

s32 abs(s32 v);      /* the compiler's own */

#define TS_CONFETTI     0x001
#define TS_JUMP         0x002
#define TS_GUNS         0x004
#define TS_BOLTS        0x008
#define TS_FIREWORK     0x010
#define TS_SHOT0        0x020
#define TS_SHOT1        0x040
#define TS_SHOT2        0x080
#define TS_DRAGON       0x100
#define TS_LANDED       0x200
#define TS_GUNS_OUT     0x400
#define TS_TURN_DONE    0x800
#define TS_LIFT_DONE    0x1000

#define GUN_TARGETS     35      /* the locator node with the guns' targets */

s32 TsutomuMover_Init(TsutomuMover *a);                           /* 801DB20C */
s32 TsutomuMover_Run(TsutomuMover *a, TsutomuCommand *c);         /* 801DB288 */
SVECTOR *TsutomuStage_Aim(SVECTOR *out, SVECTOR *from, SVECTOR *to);      /* 801DB9F0 */
s32 TsutomuStage_Cues(StageRecordHead *stage);                    /* 801DBFD8 */
s32 TsutomuStage_EventCamera(void);                               /* 801DC458 */
s32 TsutomuStage_SetRig(void);                                    /* 801DC620 */
s32 TsutomuStage_Float(void);                                     /* 801DC6DC */
s32 TsutomuJump_Step(StageRecordHead *stage);                     /* 801DCA10 */
s32 TsutomuDragon_Step(StageRecordHead *stage);                   /* 801DD0C0 */
s32 TsutomuFirework_Step(StageRecordHead *stage);                 /* 801DD51C */
s32 TsutomuBolts_Step(StageRecordHead *stage);                    /* 801DDC68 */
s32 TsutomuGuns_Step(StageRecordHead *stage);                     /* 801DE4F0 */
s32 TsutomuShot_Step(StageRecordHead *stage, s32 gun);            /* 801DEBB4 */
s32 TsutomuSpark_Add(SVECTOR *pos, s32 vx, s32 vy, s32 vz, s8 semi);      /* 801DF0A8 */
s32 TsutomuSparks_Draw(void);                                     /* 801DF138 */
s32 TsutomuConfetti_Init(void);                                   /* 801DF2D4 */
s32 TsutomuConfetti_Setup(void);                                  /* 801DF328 */
s32 TsutomuConfetti_Add(void);                                    /* 801DF410 */
s32 TsutomuConfetti_Draw(void);                                   /* 801DF528 */
s32 TsutomuFlyer_Add(SVECTOR *pos, s32 x, s32 y, s32 z);          /* 801DF8D8 */
s32 TsutomuFlyers_Draw(void);                                     /* 801DF9D0 */
s32 TsutomuChain_Init(void);                                      /* 801DFB08 */
s32 TsutomuStage_DrawRope(s16 a, s16 b, s16 c, s16 d);            /* 801E0090 */
s32 TsutomuLamps_Draw(void);                                      /* 801E0340 */
u8 *TsutomuMesh_Init(u8 *arena);                                  /* 801E06A8 */
s32 TsutomuMesh_Draw(void);                                       /* 801E0A3C */
s32 TsutomuStage_DrawWall(s16 a, s16 b, s16 c, s16 d, s16 n);     /* 801E0C64 */
s32 TsutomuSky_Draw(s32 height);                                  /* 801E1108 */
s32 TsutomuSprite_Draw(u8 r, u8 g, u8 b, s32 x, s32 y, s32 w, s32 h, u8 u, u8 v, u16 clut, /* 801E175C */
                       s16 uw, s16 vh, u16 tpage, s32 semi, u32 *ot);
s32 TsutomuLine_Draw(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, s16 x0, s16 y0, s16 x1, s16 y1, /* 801E192C */
                     s32 semi, u32 *ot);
s32 TsutomuStage_FloorMatrix(MATRIX *m);                          /* 801E1AC8 */

#endif
