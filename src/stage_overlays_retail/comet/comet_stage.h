/* comet_stage.h -- shared declarations of BAG2 Comet's stage overlay (stage kind 2; BUST2.BIN entry 233 item 0: DBI_ body
 * 0x928B bytes at 801DB1B8). The stage record, the packets and the executable's routines are shared with Shorty's stage. */
#ifndef COMET_STAGE_H
#define COMET_STAGE_H

#include "../shorty/shorty_stage.h"

extern TimSprite g_CometSheets[];           /* 80054E54 the stage's texture sheets (TIM table rows) */
extern ShortyRect g_CometSmokeRects[16];    /* 801E3D0C */
extern ShortyRect g_CometFlameRects[2];     /* 801E3D8C */
extern u8 g_PauseFlag;                      /* 8005E7C4 nonzero = paused */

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

/* cues, set by CometStage_Step */
extern s8 g_CometLaunched;                  /* 801E6BEB the rocket is gone */
extern s8 g_CometCrashed;                   /* 801E6BEC the rocket has hit the stage */

#endif
