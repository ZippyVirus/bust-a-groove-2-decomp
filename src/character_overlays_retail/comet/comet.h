/*
 * comet.h -- Comet's overlay (character id 2): her types, her variables and her routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x60B4) is cleared by the loader.
 */
#ifndef COMET_H
#define COMET_H

#include "../character.h"
#include "../shared/cage.h"

/* what the shared files ask for */
#define OWN(name) Comet_##name
#if P2
#define CAGE_TEX g_CometTexP2[2]
#else
#define CAGE_TEX g_CometTexP1[2]
#endif
#define CAGE_HAND comet_shown_b        /* the node the sparkles come from */
#define CAGE_SFX_RISE 0x1203
#define CAGE_SFX_SHRINK 0x1204
#define BLINK comet_blinks
#define BLINK_TIME comet_blink_time
#define BLINK_FRAME comet_eye
/* costume 2: four nodes are drawn 8 steps nearer than they are */
#define TREE_B_NEARER(number) \
    switch (number) { \
    case 17: \
    case 19: \
    case 22: \
    case 24: \
        g_OrderingTable -= 8; \
        break; \
    }

#define COMET 2

/* the executable's texture records for character 2. Retail's code starts from its own side's: one array for each side */
extern TexRecord g_CometTexP1[4];      /* 8005324C */
extern TexRecord g_CometTexP2[4];      /* 8005330C */
extern TexRecord g_EffectSheets[4];    /* 80055FCC and those of the effects that everybody uses */

/* ---- data (data.c) ---- */
extern CageState cage_state_fn[12];    /* ovl+0x5314 */
extern SVECTOR cage_rise;              /* ovl+0x5344 where a sparkle starts, from the hand's node */
extern s8 cage_frame_until[4][3];      /* ovl+0x534C [kind][frame]: the next frame, this long before the hopping ends */
extern u8 cage_cell[4][3][4];          /* ovl+0x5358 [kind][frame]: u, v, width, height */
extern s32 cage_spread[3];             /* ovl+0x5388 how a ring grows on the floor, in each frame: x, y, z */
extern u8 cage_flash_cell[16][4];      /* ovl+0x5398 the pictures of a flash: u, v, width, height */

/* ---- bss ---- */
extern u8 comet_eye_a;                 /* ovl+0x60B4 the shape eye A shows, 0xFF = none yet */
extern u8 comet_eye_b;                 /* ovl+0x60B5 */
extern u8 comet_mouth;                 /* ovl+0x60B6 */
extern u8 comet_blinks;                /* ovl+0x60B7 1 = both eyes blink, 2 = eye A, 3 = eye B */
extern u8 comet_blink_time;            /* ovl+0x60B8 its frames so far */
extern u8 comet_eye;                   /* ovl+0x60B9 0 open, 1 half shut, 2 shut */
extern u8 comet_stares;                /* ovl+0x60BA 1 = she does not blink by herself */
extern u8 comet_shown_a;               /* ovl+0x60BB the node each hand shows */
extern u8 comet_shown_b;               /* ovl+0x60BC */
/* node numbers, set by Comet_Setup for the costume; each one is a variable of its own in retail */
extern u8 comet_joint_zero;            /* ovl+0x60BD the node that draws hand A, */
extern u8 comet_joint_one;             /* ovl+0x60BE and its first three shapes */
extern u8 comet_joint_two;             /* ovl+0x60BF */
extern u8 comet_joint_three;           /* ovl+0x60C0 */
extern u8 comet_joint_four;            /* ovl+0x60C1 the same for hand B */
extern u8 comet_joint_five;            /* ovl+0x60C2 */
extern u8 comet_joint_six;             /* ovl+0x60C3 */
extern u8 comet_joint_seven;           /* ovl+0x60C4 */
extern u8 comet_joint_eight;           /* ovl+0x60C5 hand A's fourth shape */
extern u8 comet_joint_nine;            /* ovl+0x60C6 hand B's */
extern u8 comet_joint_ten;             /* ovl+0x60C7 the node of body part 0, */
extern u8 comet_joint_eleven;          /* ovl+0x60C8 of hand A's part, */
extern u8 comet_joint_twelve;          /* ovl+0x60C9 and of hand B's */
extern Particle cage_particle[PARTICLES]; /* ovl+0x60D4 */
/* the attack: two slots, so that a second one can start while the first still ends */
extern s32 cage_state[2];              /* ovl+0x6494 CAGE_... */
extern s32 cage_frames[2];             /* ovl+0x649C how long the attack was asked to take */
extern s32 cage_timer[2];              /* ovl+0x64A4 */
extern Bouncer cage_bouncer[2];        /* ovl+0x64B4 for the target and its companion */
extern Ring cage_ring[CAGE_RINGS];     /* ovl+0x64E4 */
extern CageActors cage_actor;          /* ovl+0x68D4 */
extern CageSpark cage_spark[CAGE_SPARKS]; /* ovl+0x68E4 */
extern u8 cage_stage_event;            /* ovl+0x69E4 1: stage 11 still has to answer the hit */

/* ---- routines, in retail's order ---- */
void Comet_GetActors(Actor *a, Actor **out);             /* ovl+0x0004 */
void Comet_SwapActors(Actor **actors);                   /* ovl+0x0080 */
void Comet_AttackReset(Actor *a);                        /* ovl+0x00A4 */
void Comet_AttackStart(Actor *a, int frames, int value); /* ovl+0x0194 */
void Comet_AttackUpdate(Actor *a);                       /* ovl+0x0240 */
int Comet_StateIdle(Actor *a, int slot);                 /* ovl+0x0390 */
int Comet_StateRise(Actor *a, int slot);                 /* ovl+0x0398 */
int Comet_StateFly(Actor *a, int slot);                  /* ovl+0x04DC */
int Comet_StateDrop(Actor *a, int slot);                 /* ovl+0x08C0 */
int Comet_StateJudge(Actor *a, int slot);                /* ovl+0x093C */
int Comet_StateShrink(Actor *a, int slot);               /* ovl+0x0AFC */
int Comet_StateHop(Actor *a, int slot);                  /* ovl+0x0D78 */
int Comet_StateHopGlow(Actor *a, int slot);              /* ovl+0x0EE4 */
int Comet_StateGrow(Actor *a, int slot);                 /* ovl+0x11F0 */
int Comet_StateRest(Actor *a, int slot);                 /* ovl+0x13BC */
int Comet_StateMiss(Actor *a, int slot);                 /* ovl+0x144C */
int Comet_StateCounter(Actor *a, int slot);              /* ovl+0x14B8 */
int Comet_BouncersOn(void);                              /* ovl+0x16D0 */
int Comet_Burst(void);                                   /* ovl+0x173C */
int Comet_BouncersInit(int slot);                        /* ovl+0x18A4 */
int Comet_BouncersDraw(int slot);                        /* ovl+0x199C */
int Comet_GlowDraw(SVECTOR *at, Actor *t, int slot);     /* ovl+0x1C34 */
int Comet_ParticlesOff(void);                            /* ovl+0x1E68 */
Particle *Comet_ParticleAdd(SVECTOR *at, SVECTOR *speed, s8 phase); /* ovl+0x1E8C */
int Comet_ParticlesMove(void);                           /* ovl+0x1F38 */
int Comet_ParticlesDraw(void);                           /* ovl+0x1FAC */
int Comet_RingsUpdate(void);                             /* ovl+0x2138 */
int Comet_RingsLand(void);                               /* ovl+0x22BC */
int Comet_FlashAdd(SVECTOR *at, s8 vx, s8 vy, s8 vz);    /* ovl+0x246C */
int Comet_FlashesDraw(void);                             /* ovl+0x24FC */
int Comet_RingSpawn(Ring *ring, SVECTOR *at, SVECTOR *turn, int size); /* ovl+0x26D4 */
int Comet_RingDraw(Ring *ring);                          /* ovl+0x28C4 */
int Comet_SparksOff(void);                               /* ovl+0x2E2C */
int Comet_SparkAdd(SVECTOR *at);                         /* ovl+0x2E54 */
int Comet_SparksMove(void);                              /* ovl+0x2FBC */
int Comet_SparksDraw(void);                              /* ovl+0x3118 */
void Comet_SpriteTurned(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle, s32 semi, u32 *ot); /* ovl+0x3284 */
void Comet_SpriteStanding(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot); /* ovl+0x3624 */
void Comet_NodeMap(Actor *a);                            /* ovl+0x3878 g_CharSetup[side][2] */
/* Comet_TreeWalkA(Node *n) is nested in the next one; ovl+0x3A38 */
void Comet_DrawTreeA(Node *root);                        /* ovl+0x3B5C the executable draws costume 1 with it, */
/* Comet_TreeWalkB(Node *n) is nested in the next one; ovl+0x3BA4 */
void Comet_DrawTreeB(Node *root);                        /* ovl+0x3D08 and costume 2 with this one */
void Comet_Event(Actor *a, unsigned code);               /* ovl+0x3D50 g_ActorEventHandlers[side][2] */
void Comet_AttackEvent(Actor *a, int value, int frames); /* ovl+0x47C4 g_CharAttackEventTable[side][2] */
void Comet_Blink(Actor *a, int command);                 /* ovl+0x47EC */
void Comet_PrePose(Actor *a);                            /* ovl+0x4A70 g_CharPrePoseTable[side][2] */
void Comet_PostPose(Actor *a);                           /* ovl+0x4A78 g_CharPostPoseTable[side][2] */
void Comet_Setup(Actor *a);                              /* ovl+0x4B68 g_CharInit[side][2] */

#endif
