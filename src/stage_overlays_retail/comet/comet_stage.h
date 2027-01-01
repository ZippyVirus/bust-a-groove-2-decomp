/* comet_stage.h -- shared declarations of BAG2 Comet's stage overlay (stage kind 2; BUST2.BIN entry 233 item 0: DBI_ body
 * 0x928B bytes at 801DB1B8). The stage record, the packets and the executable's routines are shared with Shorty's stage. */
#ifndef COMET_STAGE_H
#define COMET_STAGE_H

#include "../shorty/shorty_stage.h"
#include "../../character_overlays_retail/shared/copy_rotation.h"

extern TimSprite g_CometSheets[];           /* 80054E54 the stage's texture sheets (TIM table rows) */
extern ShortyRect g_CometSmokeRects[16];    /* 801E3D0C */
extern ShortyRect g_CometFlameRects[2];     /* 801E3D8C */
extern ShortyRect g_CometFigureRects[6];    /* 801E3D9C */
extern u8 g_PauseFlag;                      /* 8005E7C4 nonzero = paused */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);                         /* 8004633C */
s32 SquareRoot0(s32 v);                                           /* 800452DC */
void Sprite3D_DrawFT4Rotated(u8 r, u8 g, u8 b, SVECTOR *pos, /* 8002E580 */
     u8 u, u8 v, u16 clut, s32 w, s32 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot);

/* The stage's rocket (model node 7, object 1). It can lift off and, later, fly back in and crash. */
typedef struct {                /* 0x50 bytes: one flight */
    VECTOR from;                /* +0x00 start */
    VECTOR pos;                 /* +0x10 */
    VECTOR unused20;
    s16 speed;                  /* +0x30 */
    s32 phase;                  /* +0x34 angle 0..0x400; its sine is the share of the way flown */
    s32 roll;                   /* +0x38 */
    s32 rollSpeed;              /* +0x3C */
    s32 distance;               /* +0x40 */
    s16 timer;                  /* +0x44 */
    s8 unused46, unused47;
    s8 smoking;                 /* +0x48 */
    s8 state;                   /* +0x49 */
    s32 unused4c;
} CometFlight;

extern CometFlight g_CometCrash;            /* 801E4484 the flight back in */
extern CometFlight g_CometLaunch;           /* 801E44D4 the lift-off */
extern VECTOR g_CometFlightWay;             /* 801E6BB4 end minus start, used by both flights */

/* one of the 11 figures that walk along the points of node 18 */
typedef struct {                /* 0x10 bytes */
    SVECTOR pos;                /* +0x00 */
    s16 baseY;                  /* +0x08 */
    s16 unused0a;
    s8 kind;                    /* +0x0C 0..5; 6 would be invisible */
    s8 point;                   /* +0x0D the point it walks to */
    s8 phase;                   /* +0x0E */
    s8 walking;                 /* +0x0F */
} CometFigure;

/* a puff of smoke from one of the two cannons (nodes 13 and 17) */
typedef struct {                /* 0x2C bytes */
    SVECTOR pos;                /* +0x00 */
    s32 unused08;
    s16 shade;                  /* +0x0C */
    s16 pad0e;
    VECTOR vel;                 /* +0x10 20.12 */
    s16 unused20;
    s16 age;                    /* +0x22 */
    s16 delay;                  /* +0x24 */
    s8 frame;                   /* +0x26 */
    s8 done;                    /* +0x27 */
    s8 shots;                   /* +0x28 */
} CometPuff;

/* a piece that flies off the crashed rocket */
typedef struct {                /* 0x28 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 */
    SVECTOR unused10, unused18;
    s16 size;                   /* +0x20 */
    s16 turn;                   /* +0x22 */
    s8 landed;                  /* +0x24 */
    s8 state;                   /* +0x25 */
    s16 pad26;
} CometDebris;

/* a firework shell, or one of the sparks it bursts into */
typedef struct {                /* 0x30 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 */
    s16 radius;                 /* +0x10 distance from the shell */
    s16 unused12, unused14, pad16;
    s32 turn;                   /* +0x18 direction from the shell */
    s16 state;                  /* +0x1C */
    s16 timer;                  /* +0x1E */
    s16 rgb[3];                 /* +0x20 */
    s16 size;                   /* +0x26 */
    s16 phase;                  /* +0x28 */
    s16 step;                   /* +0x2A brightness a frame while twinkling */
    s16 tick;                   /* +0x2C */
    s16 heard;                  /* +0x2E its sound has been played */
} CometSpark;

/* one of the six visitors that come out of the gate */
typedef struct {                /* 0x38 bytes */
    s16 kind;                   /* +0x00 0, 3 or 6: its first picture */
    s16 palette;                /* +0x02 */
    s16 leftward;               /* +0x04 never read */
    s16 unused06;
    SVECTOR pos;                /* +0x08 */
    SVECTOR vel;                /* +0x10 */
    SVECTOR unused18;
    VECTOR scale;               /* +0x20 its shadow's */
    s16 frame;                  /* +0x30 0..2 */
    s16 timer;                  /* +0x32 */
    s8 hops;                    /* +0x34 every 64th hop is a high one */
    s8 tick;                    /* +0x35 */
    s8 landed;                  /* +0x36 */
    s8 state;                   /* +0x37 0 waits, 1 flies out, 2 hops about */
} CometVisitor;

typedef struct {                /* PsyQ, 0x18 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0, x1, y1, x2, y2, x3, y3;
} POLY_F4;
typedef struct { u32 tag, code[1]; } DR_TPAGE;      /* PsyQ */

void SetPolyF4(void *p);                                          /* 8004AE4C */
s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);                      /* 8004ACFC */
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);      /* 8004AF6C */

/* one of the 21 lamps at the vertices 6 to 26 of node 18 */
typedef struct {                /* 0x18 bytes */
    SVECTOR pos;                /* +0x00 */
    u8 r, g, b;                 /* +0x08 */
    u8 pad0b;
    s16 xscale, yscale;         /* +0x0C */
    s16 kind;                   /* +0x10 its picture */
    s16 palette;                /* +0x12 */
    s16 bias;                   /* +0x14 ordering-table entries */
    s16 pad16;
} CometLamp;

/* the sliding puzzle on the big screen */
typedef struct {                /* 0x10 bytes */
    s16 steps;                  /* +0x00 steps of the move so far; 3 end it */
    s16 state;                  /* +0x02 0..3 a move and its direction, 4 waits */
    s16 skip;                   /* +0x04 1 in every other frame */
    s16 turn;                   /* +0x06 place in g_CometScreenOrder */
    s16 wait;                   /* +0x08 */
    s16 unused0a;
    s8 room[4];                 /* +0x0C moves made, per direction; a direction stops at 2 */
} CometScreen;

/* a sign that flickers because its palette is exchanged */
typedef struct {                /* 0x12 bytes */
    s16 phase;                  /* +0x00 */
    s16 count;                  /* +0x02 */
    s16 timer;                  /* +0x04 */
    s16 from[2];                /* +0x06 the two palettes, as rows below the sheets' first one */
    s16 to;                     /* +0x0A the palette row that is overwritten */
    s16 sheet;                  /* +0x0C */
    s16 state;                  /* +0x0E 0 waits, 1 flickers */
    s16 unused10;
} CometSign;

/* a bulb of the two frames of running lights */
typedef struct {                /* 0x14 bytes */
    SVECTOR pos;                /* +0x00 */
    s16 lit;                    /* +0x08 */
    s16 timer;                  /* +0x0A */
    s16 shade;                  /* +0x0C */
    s16 count;                  /* +0x0E */
    s16 index;                  /* +0x10 */
    s16 state;                  /* +0x12 -1 start, 0 all blink, 1 dark, 2 light up in turn, 3 go out in turn */
} CometBulb;
typedef struct {                /* what the bulbs of a frame share */
    s16 bulbs;                  /* +0x00 */
    s16 unused02;
    s16 wave;                   /* +0x04 1 = the last bulb is lit, 2 = it is dark again */
    s16 rounds;                 /* +0x06 */
} CometFrame;

extern CometLamp g_CometLamps[21];          /* 801E68E4 */
extern ShortyRect g_CometLampRects[5];      /* 801E3E14 */
extern s16 g_CometLampKinds[22];            /* 801E3E90 */
extern s16 g_CometLampWidths[18];           /* 801E3EBC */
extern s16 g_CometLampHeights[22];          /* 801E3EE0 */
extern CometScreen g_CometScreen;           /* 801E6524 */
extern s32 g_CometScreenOrder[16];          /* 801E3F0C */
typedef struct { s16 y, x; } CometScroll;
extern CometScroll g_CometScroll;           /* 801E6ADC */
extern CometSign g_CometSigns[7];           /* 801E6534 */
extern TimSprite *g_CometSignSheets[7];     /* 801E4454 */
extern CometBulb g_CometBulbsA[24];         /* 801E65B4 */
extern CometBulb g_CometBulbsB[16];         /* 801E6794 */
extern CometFrame g_CometFrames[2];         /* 801E68D4 */
extern VECTOR g_CometFrameCornersA[4];      /* 801E3F4C */
extern VECTOR g_CometFrameCornersB[4];      /* 801E3F8C */
extern s32 g_CometFrameCornerB[4];          /* 801E3FCC the corners' bulbs */
extern CometFigure g_CometParade[11];       /* 801E5094 */
extern CometPuff g_CometPuffs[2][25];       /* 801E4634 */
extern CometDebris g_CometDebris[10];       /* 801E4F04 */
extern CometSpark g_CometSparks0[4][8];     /* 801E5144 */
extern CometSpark g_CometSparks1[4][8];     /* 801E5744 */
extern CometSpark g_CometSparks2[4][8];     /* 801E5D44 */
extern CometSpark g_CometShells[3];         /* 801E6344; CometStage_Setup also fills a fourth, over g_CometVisitors */
extern CometVisitor g_CometVisitors[6];     /* 801E63D4 */
extern VECTOR g_CometGateScale;             /* 801E6BD4 */
extern ShortyRect g_CometVisitorRects[9];   /* 801E3DCC */
extern s8 g_CometVisitorSide;               /* 801E3E8C */
extern VECTOR g_CometSway;                  /* 801E6BF4 two angles: the shear and the height of objects 3 and 4 */

extern s8 g_StageFeverCueKind;              /* 8005FC03 */
extern u8 g_StageFeverCue;                  /* 8005FC82 */
extern s16 g_BarFrames;                     /* 8005FC04 */

/* cues, set by CometStage_Step */
extern s8 g_CometGateState;                 /* 801E6BE4 1 opens, 2 open, 3 closes */
extern s8 g_CometSwayOn;                    /* 801E6BE5 */
extern s8 g_CometBarCount;                  /* 801E6BE6 */
extern s8 g_CometCannonState;               /* 801E6BE7 1 swings to the middle, 2 fires */
extern s8 g_CometUnused6BE8;                /* 801E6BE8 */
extern s8 g_CometScreenOn;                  /* 801E6BE9 */
extern s8 g_CometCrashOn;                   /* 801E6BEA */
extern s8 g_CometVisitorsDone;              /* 801E6BED */
extern s8 g_CometLaunched;                  /* 801E6BEB the rocket is gone */
extern s8 g_CometCrashed;                   /* 801E6BEC the rocket has hit the stage */

s32 Comet_Stepper(s16 x, s16 y, s16 tx, s16 ty, s16 *out, s16 n); /* 801E220C shorty/stepper.c */
void CometBillboard_Turned(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E0744 */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot);
void CometBillboard_BaseH(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E2D68 */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
void CometFloor_Draw(void);                                       /* 801E3508 */
u8 *CometFloor_Init(u8 *arena);                                   /* 801E3834 */
void CometStage_TurnNode21(void);                                 /* 801DBC3C */
void CometStage_Sway(void);                                       /* 801DF648 */
void CometRocket_InitCrash(StageRecordHead *stage);               /* 801DC258 */
void CometRocket_InitLaunch(void);                                /* 801DC700 */
void CometRocket_Crash(StageRecordHead *stage);                   /* 801DB9A0 */
void CometRocket_Launch(StageRecordHead *stage);                  /* 801DC7A4 */
void CometParade_Init(void);                                      /* 801DCAA0 */
void CometParade_Start(void);                                     /* 801DCBAC */
void CometParade_Step(void);                                      /* 801DCC9C */
void CometParade_DrawPaused(CometFigure *f);                      /* 801DCF14 */
void CometCannon_InitPuff(CometPuff *p, s32 side);                /* 801DCFE8 */
void CometCannon_Step(void);                                      /* 801DD280 */
void CometCannon_StepPuff(CometPuff *p, s32 side);                /* 801DD65C */
void CometCannon_DrawPuff(CometPuff *p);                          /* 801DD790 */
void CometDebris_Init(void);                                      /* 801DD890 */
void CometDebris_Step(void);                                      /* 801DD9E8 */
void CometDebris_Draw(void);                                      /* 801DDC10 */
void CometGate_Init(void);                                        /* 801DDCF4 */
void CometGate_Step(void);                                        /* 801DDD10 */
void CometFirework_Init(CometSpark *s, CometSpark *shell, s8 row, s8 k);  /* 801DE100 */
void CometFirework_Step(void);                                    /* 801DE29C */
void CometVisitors_Init(void);                                    /* 801DEB5C */
void CometVisitors_Step(void);                                    /* 801DED94 */
void CometVisitors_Draw(s16 i);                                   /* 801DF084 */
void CometVisitors_DrawShadow(s32 i);                             /* 801DF2EC */
void CometBillboard_TurnedCam(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E28A0 */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot);
void CometTex_ResetScroll(void);                                  /* 801DF720 */
void CometTex_Scroll(TimSprite *row, s32 x, s32 y, s32 w, s32 h, s32 speed, s32 dir);     /* 801DF734 */
void CometBillboard_Base(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801DFD2C */
     u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 xscale, s32 yscale, s32 semi, u32 *ot);
void CometBulb_Step(CometBulb *b, CometFrame *f);                 /* 801E1394 */
void CometLamps_Init(void);                                       /* 801DF9FC */
void CometLamps_Draw(void);                                       /* 801DFBC8 */
void CometScreen_Init(void);                                      /* 801DFF8C */
void CometScreen_Step(void);                                      /* 801E0024 */
void CometSigns_Init(void);                                       /* 801E0378 */
void CometSigns_Step(void);                                       /* 801E05D8 */
void CometBulbs_Init(void);                                       /* 801E0AE4 */
void CometBulbs_StepA(void);                                      /* 801E0BDC */
void CometBulbs_StepB(void);                                      /* 801E0FC4 */
void CometRunner_Init(void);                                      /* 801E156C */
void CometRunner_Step(void);                                      /* 801E15F8 */
void CometSky_Draw(void);                                         /* 801E2360 */
void CometStage_EventCamera(void);                                /* 801E2C5C */

#endif
