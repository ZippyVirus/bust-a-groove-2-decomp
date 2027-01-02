/*
 * hiro.h -- Hiro's overlay (character id 8): his types, his variables and his routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x50B8) is cleared by the loader.
 */
#ifndef HIRO_H
#define HIRO_H

#include "../character.h"
#include "../shared/card.h"

/* what the shared files ask for */
#define OWN(name) Hiro_##name
#define CARD_HAND hiro_shown_b
#define CARD_SFX_HIT 0x1805
#define CARD_TEX card_tex[1]
#define CARD_FLAT_U (card.picture * 128)
#define CARD_FLAT_V 128
#define CARD_U CARD_FLAT_U
#define CARD_V CARD_FLAT_V
#define CARD_CLUT (CARD_TEX.clut + (card.picture * 192 + 64))
#define BLINK hiro_blink
#define BLINK_TIME hiro_blink_time
#define BLINK_FRAME hiro_blink_frame

#define HIRO 8

/* His prop is a model of its own: node 0 is the thing in his hand, node 1 (second costume) the thing on his head. */
#define PROP_NODES (P2 ? g_PropNodesP2 : g_PropNodesP1)

/* ---- types ---- */
typedef struct {                       /* the thing from his hand after he let go of it, 0x28 bytes */
    MATRIX m;                          /* +0x00 its rotation as it was in the hand, and its place now */
    s16 from_y;                        /* +0x20 the height it started at */
    s16 angle;                         /* +0x22 how far it has fallen: half a turn, 0x800, is all the way */
    u8 on;                             /* +0x24 */
} HandProp;

typedef struct {                       /* the thing from his head, 0x30 bytes */
    MATRIX m;                          /* +0x00 the same */
    SVECTOR turn;                      /* +0x20 */
    s16 from_y;                        /* +0x28 */
    s16 angle;                         /* +0x2A a quarter turn, 0x400, is all the way */
    s16 event;                         /* +0x2C the event that started it */
    u8 on;                             /* +0x2E it is in the air */
    u8 thrown;                         /* +0x2F it has left his head in this match */
} HeadProp;

typedef struct {                       /* the smoke, which the USA release never draws */
    SVECTOR pos;                       /* +0x00 where it starts, in the world */
    s16 timer;                         /* +0x08 frames since the picture changed */
    s16 unk0A;
    u8 count;                          /* +0x0C puffs so far */
    u8 frame;                          /* +0x0D picture 1..20 */
    u8 state;                          /* +0x0E 1 = it is there */
} Smoke;

/* the executable's texture records for character 8, for each side */
extern TexRecord g_HiroTex[2][4];      /* 80053A2C */

/* ---- data (data.c) ---- */
extern VECTOR hiro_head_prop_at;       /* ovl+0x5070 where the thing on his head is, from node 25 */
extern SVECTOR hiro_smoke_from;        /* ovl+0x5080 where the smoke comes from, from his head */
extern SVECTOR hiro_smoke_from_2;      /* ovl+0x5088 the same place again, for the second puff */
extern TexRecord *card_tex;            /* ovl+0x5090 this side's row of them */
extern CardState card_state_fn[9];     /* ovl+0x5094 */

/* ---- bss ---- */
extern u8 hiro_eye_a;                  /* ovl+0x50B8 the picture each eye shows, 0xFF = none yet */
extern u8 hiro_eye_b;                  /* ovl+0x50B9 */
extern u8 hiro_blink;                  /* ovl+0x50BA 1 = both eyes blink, 2 and 3 = one of them, 0 = none */
extern u8 hiro_blink_time;             /* ovl+0x50BB frames since it started */
extern u8 hiro_blink_frame;            /* ovl+0x50BC 0 open, 1 half shut, 2 shut */
extern u8 hiro_no_blink;               /* ovl+0x50BD 1 = no blink starts by chance */
extern u8 hiro_shown_a;                /* ovl+0x50BE the node each hand shows */
extern u8 hiro_shown_b;                /* ovl+0x50BF */
extern HandProp hiro_hand_prop;        /* ovl+0x50C8 */
extern HeadProp hiro_head_prop;        /* ovl+0x50F8 */
extern Smoke hiro_smoke;               /* ovl+0x5128 */
extern u8 hiro_smoke_row;              /* ovl+0x5138 the palette the smoke shows, 0xFF = none yet */
/* the attack: two slots, so that a second one can start while the first still ends. They share one card */
extern s32 card_state[2];              /* ovl+0x5140 CARD_... */
extern s32 card_frames[2];             /* ovl+0x5148 how long the attack was asked to take */
extern s32 card_timer[2];              /* ovl+0x5150 */
extern CardActors card_actor;          /* ovl+0x5158 */
extern SVECTOR card_start[2];          /* ovl+0x5168 where the card was thrown */
extern Card card;                      /* ovl+0x5178 */
extern Ribbon card_ribbon[CARD_RIBBONS]; /* ovl+0x51A8 one for each corner: top, right, left, bottom */
extern u8 card_stage_event;            /* ovl+0x5238 1: stage 11 still has to answer the hit */

/* ---- routines, in retail's order ---- */
void Hiro_PropReset(Actor *a);                                /* ovl+0x0058 */
void Hiro_PropEvent(Actor *a, s16 code);                      /* ovl+0x0124 */
void Hiro_PropUpdate(Actor *a);                               /* ovl+0x04CC */
void Hiro_SmokeMaybe(Actor *a);                               /* ovl+0x052C */
void Hiro_PropDraw(Actor *a);                                 /* ovl+0x0574 */
void Hiro_FlightDraw(void);                                   /* ovl+0x070C */
void Hiro_SmokeStart(Actor *a);                               /* ovl+0x0860 */
void Hiro_SmokeAnimate(Actor *a);                             /* ovl+0x0920 never called */
void Hiro_SmokeFrame(Actor *a, int which);                    /* ovl+0x0F30 never called */
void Hiro_GetActors(Actor *a, Actor **out);                   /* ovl+0x1014 */
void Hiro_SwapActors(Actor **actors);                         /* ovl+0x1090 */
void Hiro_AttackReset(Actor *a);                              /* ovl+0x10B4 */
void Hiro_AttackStart(Actor *a, int frames, int value);       /* ovl+0x1164 */
void Hiro_AttackUpdate(Actor *a);                             /* ovl+0x1244 */
int Hiro_StateIdle(Actor *a, int slot);                       /* ovl+0x1318 */
int Hiro_StateHold(Actor *a, int slot);                       /* ovl+0x1320 */
int Hiro_StateThrow(Actor *a, int slot);                      /* ovl+0x1548 */
int Hiro_StateJudge(Actor *a, int slot);                      /* ovl+0x16F0 */
int Hiro_StateHit(Actor *a, int slot);                        /* ovl+0x19E8 */
int Hiro_StateFall(Actor *a, int slot);                       /* ovl+0x1B78 */
int Hiro_StateDone(Actor *a, int slot);                       /* ovl+0x1CBC */
int Hiro_StateCounter(Actor *a, int slot);                    /* ovl+0x1CD8 */
int Hiro_StateMiss(Actor *a, int slot);                       /* ovl+0x1ED0 */
int Hiro_CardToScreen(void);                                  /* ovl+0x2064 */
int Hiro_CardReset(void);                                     /* ovl+0x2114 */
int Hiro_CardMove(SVECTOR *from, SVECTOR *to, Card *c);       /* ovl+0x2204 */
int Hiro_CardFlat(s16 x, s16 y, s16 w, s16 h, s16 dx, s16 dy); /* ovl+0x2378 */
int Hiro_CardDraw(s8 shift);                                  /* ovl+0x249C */
int Hiro_ViewToWorld(SVECTOR *in, SVECTOR *out);              /* ovl+0x2850 */
int Hiro_RibbonAdd(Ribbon *r, DVECTOR *at);                   /* ovl+0x29AC */
int Hiro_RibbonAddXY(Ribbon *r, s16 x, s16 y);                /* ovl+0x2A20 */
int Hiro_RibbonsSpread(void);                                 /* ovl+0x2A90 */
int Hiro_RibbonClear(Ribbon *r);                              /* ovl+0x2B2C */
int Hiro_RibbonDraw(Ribbon *a, Ribbon *b);                    /* ovl+0x2B54 */
int Hiro_RibbonDrawLate(Ribbon *a, Ribbon *b);                /* ovl+0x2E04 */
int Hiro_QuadGT4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, u32 *ot); /* ovl+0x3090 */
int Hiro_QuadG4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, s32 semi, u32 *ot); /* ovl+0x32FC */
void Hiro_NodeMap(Actor *a);                                  /* ovl+0x3544 g_CharSetup[side][8] */
void Hiro_Event(Actor *a, unsigned code);                     /* ovl+0x3654 g_ActorEventHandlers[side][8] */
void Hiro_AttackEvent(Actor *a, int value, int frames);       /* ovl+0x3D28 g_CharAttackEventTable[side][8] */
void Hiro_Blink(Actor *a, int command);                       /* ovl+0x3D50 */
void Hiro_PrePose(Actor *a);                                  /* ovl+0x3FD4 g_CharPrePoseTable[side][8] */
void Hiro_PostPose(Actor *a);                                 /* ovl+0x3FF4 g_CharPostPoseTable[side][8] */
void Hiro_Setup(Actor *a);                                    /* ovl+0x40C0 g_CharInit[side][8] */

#endif
