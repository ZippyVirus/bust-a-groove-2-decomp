/*
 * hustle_kong.h -- Hustle Kong's overlay (character id 17): his types, his variables and his routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x39EC) is cleared by the loader.
 */
#ifndef HUSTLE_KONG_H
#define HUSTLE_KONG_H

#include "../character.h"
#include "../shared/card.h"

/* what the shared files ask for */
#define OWN(name) HustleKong_##name
#define PLAIN(name) HustleKong_##name
#define CARD_HAND hustle_kong_shown_b
#define CARD_SFX_HIT 0x2103
#define CARD_TEX card_tex[2]
#define CARD_FLAT_U (CARD_TEX.u + card.picture * 128)
#define CARD_FLAT_V CARD_TEX.v
#define CARD_U (card.picture * 128)
#define CARD_V 0
#define CARD_CLUT (CARD_TEX.clut + card.picture * 64)
#define PLAIN_BLINK hustle_kong_blink
#define PLAIN_TIME hustle_kong_blink_time
#define PLAIN_FRAME hustle_kong_blink_frame
#define PLAIN_EVENT 101                /* the events 101..103 show his eyes open, half shut and shut */

#define HUSTLE_KONG 17

/* the executable's texture records for character 17, for each side */
extern TexRecord g_HustleKongTex[2][4]; /* 8005456C */

/* ---- data (data.c) ---- */
extern TexRecord *card_tex;            /* ovl+0x2D20 this side's row of them */
extern CardState card_state_fn[9];     /* ovl+0x2D24 */

/* ---- bss ---- */
extern u8 hustle_kong_eyes;            /* ovl+0x39EC the shape the eyes show, 0xFF = none yet */
extern u8 hustle_kong_blink;           /* ovl+0x39ED 1 = a blink runs */
extern u8 hustle_kong_blink_time;      /* ovl+0x39EE frames since it started */
extern u8 hustle_kong_blink_frame;     /* ovl+0x39EF 0 open, 1 half shut, 2 shut */
extern u8 hustle_kong_shown_a;         /* ovl+0x39F0 the node each hand shows */
extern u8 hustle_kong_shown_b;         /* ovl+0x39F1 */
/* the attack: two slots, so that a second one can start while the first still ends. They share one card */
extern s32 card_state[2];              /* ovl+0x39F4 CARD_... */
extern s32 card_frames[2];             /* ovl+0x39FC how long the attack was asked to take */
extern s32 card_timer[2];              /* ovl+0x3A04 */
extern CardActors card_actor;          /* ovl+0x3A0C */
extern SVECTOR card_start[2];          /* ovl+0x3A1C where the card was thrown */
extern Card card;                      /* ovl+0x3A2C */
extern Ribbon card_ribbon[CARD_RIBBONS]; /* ovl+0x3A5C one for each corner: top, right, left, bottom */
extern u8 card_stage_event;            /* ovl+0x3AEC 1: stage 11 still has to answer the hit */

/* ---- routines, in retail's order ---- */
void HustleKong_GetActors(Actor *a, Actor **out);             /* ovl+0x0004 */
void HustleKong_SwapActors(Actor **actors);                   /* ovl+0x0080 */
void HustleKong_AttackReset(Actor *a);                        /* ovl+0x00A4 */
void HustleKong_AttackStart(Actor *a, int frames, int value); /* ovl+0x0154 */
void HustleKong_AttackUpdate(Actor *a);                       /* ovl+0x0234 */
int HustleKong_StateIdle(Actor *a, int slot);                 /* ovl+0x0308 */
int HustleKong_StateHold(Actor *a, int slot);                 /* ovl+0x0310 */
int HustleKong_StateThrow(Actor *a, int slot);                /* ovl+0x0538 */
int HustleKong_StateJudge(Actor *a, int slot);                /* ovl+0x06E0 */
int HustleKong_StateHit(Actor *a, int slot);                  /* ovl+0x09D8 */
int HustleKong_StateFall(Actor *a, int slot);                 /* ovl+0x0B68 */
int HustleKong_StateDone(Actor *a, int slot);                 /* ovl+0x0CAC */
int HustleKong_StateCounter(Actor *a, int slot);              /* ovl+0x0CC8 */
int HustleKong_StateMiss(Actor *a, int slot);                 /* ovl+0x0EC0 */
int HustleKong_CardToScreen(void);                            /* ovl+0x1054 */
int HustleKong_CardReset(void);                               /* ovl+0x1104 */
int HustleKong_CardMove(SVECTOR *from, SVECTOR *to, Card *c); /* ovl+0x11F4 */
int HustleKong_CardFlat(s16 x, s16 y, s16 w, s16 h, s16 dx, s16 dy); /* ovl+0x1368 */
int HustleKong_CardDraw(s8 shift);                            /* ovl+0x148C */
int HustleKong_ViewToWorld(SVECTOR *in, SVECTOR *out);        /* ovl+0x1834 */
int HustleKong_RibbonAdd(Ribbon *r, DVECTOR *at);             /* ovl+0x1990 */
int HustleKong_RibbonAddXY(Ribbon *r, s16 x, s16 y);          /* ovl+0x1A04 */
int HustleKong_RibbonsSpread(void);                           /* ovl+0x1A74 */
int HustleKong_RibbonClear(Ribbon *r);                        /* ovl+0x1B10 */
int HustleKong_RibbonDraw(Ribbon *a, Ribbon *b);              /* ovl+0x1B38 */
int HustleKong_RibbonDrawLate(Ribbon *a, Ribbon *b);          /* ovl+0x1DE8 */
int HustleKong_QuadGT4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, u32 *ot); /* ovl+0x2074 */
int HustleKong_QuadG4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, s32 semi, u32 *ot); /* ovl+0x22E0 */
void HustleKong_NodeMap(Actor *a);                            /* ovl+0x2528 g_CharSetup[side][17] */
void HustleKong_Event(Actor *a, unsigned code);               /* ovl+0x2638 g_ActorEventHandlers[side][17] */
void HustleKong_AttackEvent(Actor *a, int value, int frames); /* ovl+0x2988 g_CharAttackEventTable[side][17] */
void HustleKong_Blink(Actor *a, int command);                 /* ovl+0x29B0 */
void HustleKong_PrePose(Actor *a);                            /* ovl+0x2AD4 g_CharPrePoseTable[side][17] */
void HustleKong_PostPose(Actor *a);                           /* ovl+0x2ADC g_CharPostPoseTable[side][17] */
void HustleKong_Setup(Actor *a);                              /* ovl+0x2B84 g_CharInit[side][17] */

#endif
