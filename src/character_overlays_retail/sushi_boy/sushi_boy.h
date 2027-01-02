/*
 * sushi_boy.h -- Sushi Boy's overlay (character id 13): his types, his variables and his routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x53A0) is cleared by the loader.
 */
#ifndef SUSHI_BOY_H
#define SUSHI_BOY_H

#include "../character.h"
#include "../shared/cage.h"

/* what the shared files ask for */
#define OWN(name) SushiBoy_##name
#define PLAIN(name) SushiBoy_##name
#if P2
#define CAGE_TEX g_SushiBoyTexP2[1]
#else
#define CAGE_TEX g_SushiBoyTexP1[1]
#endif
#define CAGE_HAND sushi_boy_shown_b    /* the node the sparkles come from */
#define CAGE_SFX_RISE 0x1D02
#define CAGE_SFX_SHRINK 0x1D03
#define PLAIN_BLINK sushi_boy_blink
#define PLAIN_TIME sushi_boy_blink_time
#define PLAIN_FRAME sushi_boy_blink_frame
#define PLAIN_EVENT 101                /* the events 101..103 show his eyes open, half shut and shut */

#define SUSHI_BOY 13
#define TRAIL 6

typedef struct Trail {                 /* a sprite of the glow's trail, 32 bytes */
    SVECTOR at;                        /* +0x00 */
    SVECTOR old;                       /* +0x08 where it was in the frame before */
    u8 unk10[8];
    struct Trail *leader;              /* +0x18 the one it follows, 0 = the glow itself */
    struct Trail *next;                /* +0x1C the one that follows it, 0 = none */
} Trail;

/* the executable's texture records for character 13, one array for each side as in Comet's overlay */
extern TexRecord g_SushiBoyTexP1[3];   /* 8005408C */
extern TexRecord g_SushiBoyTexP2[3];   /* 8005411C */
extern TexRecord g_EffectSheets[4];    /* 80055FCC and those of the effects that everybody uses */

/* ---- data (data.c) ---- */
extern SVECTOR sushi_boy_trail_start;  /* ovl+0x4630 where the trail starts, from node 0 */
extern SVECTOR sushi_boy_glow_place;   /* ovl+0x4638 where the glow is, from node 0 */
extern CageState cage_state_fn[12];    /* ovl+0x4640 */
extern SVECTOR cage_rise;              /* ovl+0x4670 where a sparkle starts, from the hand's node */
extern s8 cage_frame_until[4][3];      /* ovl+0x4678 [kind][frame]: the next frame, this long before the hopping ends */
extern u8 cage_cell[4][3][4];          /* ovl+0x4684 [kind][frame]: u, v, width, height */
extern s32 cage_spread[3];             /* ovl+0x46B4 how a ring grows on the floor, in each frame: x, y, z */
extern u8 cage_flash_cell[16][4];      /* ovl+0x46C4 the pictures of a flash: u, v, width, height */
extern u8 sushi_boy_palette_step[8];   /* ovl+0x5398 how far below the palette in use each version lies */

/* ---- bss ---- */
extern u8 sushi_boy_eyes;              /* ovl+0x53A0 the shape the eyes show, 0xFF = none yet */
extern u8 sushi_boy_mouth;             /* ovl+0x53A1 */
extern u8 sushi_boy_blink;             /* ovl+0x53A2 1 = a blink runs */
extern u8 sushi_boy_blink_time;        /* ovl+0x53A3 frames since it started */
extern u8 sushi_boy_blink_frame;       /* ovl+0x53A4 0 open, 1 half shut, 2 shut */
extern s16 sushi_boy_pulse;            /* ovl+0x53A6 the glow's brightness is its sine, 0..0x7FF */
extern SVECTOR sushi_boy_glow;         /* ovl+0x53A8 where the glow is now */
extern Trail sushi_boy_trail[TRAIL];   /* ovl+0x53B0 */
extern u8 sushi_boy_shown_a;           /* ovl+0x5470 the node each hand shows */
extern u8 sushi_boy_shown_b;           /* ovl+0x5471 */
extern u8 sushi_boy_palette;           /* ovl+0x5472 the palette's version in use, 0xFF = none yet */
extern Particle cage_particle[PARTICLES]; /* ovl+0x5480 */
/* the attack: two slots, so that a second one can start while the first still ends */
extern s32 cage_state[2];              /* ovl+0x5840 CAGE_... */
extern s32 cage_frames[2];             /* ovl+0x5848 how long the attack was asked to take */
extern s32 cage_timer[2];              /* ovl+0x5850 */
extern Bouncer cage_bouncer[2];        /* ovl+0x5860 for the target and its companion */
extern Ring cage_ring[CAGE_RINGS];     /* ovl+0x5890 */
extern CageActors cage_actor;          /* ovl+0x5C80 */
extern CageSpark cage_spark[CAGE_SPARKS]; /* ovl+0x5C90 */
extern u8 cage_stage_event;            /* ovl+0x5D90 1: stage 11 still has to answer the hit */

/* ---- routines, in retail's order ---- */
void SushiBoy_TrailInit(Actor *a);                          /* ovl+0x0004 */
void SushiBoy_TrailUpdate(Actor *a);                        /* ovl+0x0108 */
void SushiBoy_TrailDraw(Actor *a);                          /* ovl+0x0144 */
void SushiBoy_GetActors(Actor *a, Actor **out);             /* ovl+0x045C */
void SushiBoy_SwapActors(Actor **actors);                   /* ovl+0x04D8 */
void SushiBoy_AttackReset(Actor *a);                        /* ovl+0x04FC */
void SushiBoy_AttackStart(Actor *a, int frames, int value); /* ovl+0x05EC */
void SushiBoy_AttackUpdate(Actor *a);                       /* ovl+0x0698 */
int SushiBoy_StateIdle(Actor *a, int slot);                 /* ovl+0x07E8 */
int SushiBoy_StateRise(Actor *a, int slot);                 /* ovl+0x07F0 */
int SushiBoy_StateFly(Actor *a, int slot);                  /* ovl+0x0934 */
int SushiBoy_StateDrop(Actor *a, int slot);                 /* ovl+0x0D18 */
int SushiBoy_StateJudge(Actor *a, int slot);                /* ovl+0x0D94 */
int SushiBoy_StateShrink(Actor *a, int slot);               /* ovl+0x0F54 */
int SushiBoy_StateHop(Actor *a, int slot);                  /* ovl+0x11D0 */
int SushiBoy_StateHopGlow(Actor *a, int slot);              /* ovl+0x133C */
int SushiBoy_StateGrow(Actor *a, int slot);                 /* ovl+0x1648 */
int SushiBoy_StateRest(Actor *a, int slot);                 /* ovl+0x1814 */
int SushiBoy_StateMiss(Actor *a, int slot);                 /* ovl+0x18A4 */
int SushiBoy_StateCounter(Actor *a, int slot);              /* ovl+0x1910 */
int SushiBoy_BouncersOn(void);                              /* ovl+0x1B28 */
int SushiBoy_Burst(void);                                   /* ovl+0x1B94 */
int SushiBoy_BouncersInit(int slot);                        /* ovl+0x1CFC */
int SushiBoy_BouncersDraw(int slot);                        /* ovl+0x1DF4 */
int SushiBoy_GlowDraw(SVECTOR *at, Actor *t, int slot);     /* ovl+0x208C */
int SushiBoy_ParticlesOff(void);                            /* ovl+0x22C0 */
Particle *SushiBoy_ParticleAdd(SVECTOR *at, SVECTOR *speed, s8 phase); /* ovl+0x22E4 */
int SushiBoy_ParticlesMove(void);                           /* ovl+0x2390 */
int SushiBoy_ParticlesDraw(void);                           /* ovl+0x2404 */
int SushiBoy_RingsUpdate(void);                             /* ovl+0x2590 */
int SushiBoy_RingsLand(void);                               /* ovl+0x2714 */
int SushiBoy_FlashAdd(SVECTOR *at, s8 vx, s8 vy, s8 vz);    /* ovl+0x28C4 */
int SushiBoy_FlashesDraw(void);                             /* ovl+0x2954 */
int SushiBoy_RingSpawn(Ring *ring, SVECTOR *at, SVECTOR *turn, int size); /* ovl+0x2B2C */
int SushiBoy_RingDraw(Ring *ring);                          /* ovl+0x2D1C */
int SushiBoy_SparksOff(void);                               /* ovl+0x3284 */
int SushiBoy_SparkAdd(SVECTOR *at);                         /* ovl+0x32AC */
int SushiBoy_SparksMove(void);                              /* ovl+0x3414 */
int SushiBoy_SparksDraw(void);                              /* ovl+0x3570 */
void SushiBoy_SpriteTurned(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot); /* ovl+0x36DC */
void SushiBoy_SpriteStanding(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot); /* ovl+0x3A7C */
void SushiBoy_NodeMap(Actor *a);                            /* ovl+0x3CD0 g_CharSetup[side][13] */
void SushiBoy_PaletteSet(Actor *a, int version);            /* ovl+0x3DB8 */
void SushiBoy_Event(Actor *a, unsigned code);               /* ovl+0x3E64 g_ActorEventHandlers[side][13] */
void SushiBoy_AttackEvent(Actor *a, int value, int frames); /* ovl+0x42EC g_CharAttackEventTable[side][13] */
void SushiBoy_Blink(Actor *a, int command);                 /* ovl+0x4314 */
void SushiBoy_PrePose(Actor *a);                            /* ovl+0x4438 g_CharPrePoseTable[side][13] */
void SushiBoy_PostPose(Actor *a);                           /* ovl+0x4440 g_CharPostPoseTable[side][13] */
void SushiBoy_Setup(Actor *a);                              /* ovl+0x452C g_CharInit[side][13] */

#endif
