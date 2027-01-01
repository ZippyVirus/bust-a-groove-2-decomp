/*
 * strike.h -- Strike's overlay (character id 1): its types, its variables and its routines, with their offsets.
 *
 * One source for both sides: P1's copy is loaded at 801CC510 and P2's at 801D3B64. "ovl+" counts from there, and the
 * tools add the base of the copy they build. The bss (from ovl+0x3E18) is cleared by the loader.
 */
#ifndef STRIKE_H
#define STRIKE_H

#include "../character.h"

/* what the shared files ask for */
#define OWN(name) Strike_##name

#define STRIKE 1
#define SPARKS 128
#define RINGS 8                        /* the shards: rings round the screen's centre, */
#define RING_SHARDS 8                  /* and the shards of a ring */

typedef struct {                       /* a spark round the target, 12 bytes */
    SVECTOR pos;                       /* +0x00 */
    s16 frame;                         /* +0x08 0, 1, 2 */
    s16 on;                            /* +0x0A */
} Spark;

typedef struct {                       /* a piece of the broken screen, 12 bytes: a quad */
    s16 x, y;                          /* +0x00 its centre, in screen pixels */
    s8 dx[4], dy[4];                   /* +0x04 its corners from there */
} Shard;

typedef int (*StrikeState)(Actor *a, int slot);

/* ---- data (data.c) ---- */
extern u16 strike_centre[4];           /* ovl+0x30CC the screen's centre: x, y (two more words are 0) */
extern s8 strike_sfx_slot[2];          /* ovl+0x30D4 sound slots, other ones for each side */
extern TexRecord *strike_tex;          /* ovl+0x30D8 the side's own texture records */
extern StrikeState strike_state_fn[7]; /* ovl+0x30DC */
extern u8 strike_row_a_from[2];        /* ovl+0x3E10 palette row A: where its two versions are */
extern u8 strike_row_b_from[2];        /* ovl+0x3E14 */

/* ---- bss ---- */
extern u8 strike_row_a;                /* ovl+0x3E18 the version palette row A shows, 0xFF = none yet */
extern u8 strike_row_b;                /* ovl+0x3E19 */
extern u8 strike_face;                 /* ovl+0x3E1A the face shown, 0xFF = none yet */
extern u8 strike_spin_a;               /* ovl+0x3E1B nonzero: arm A spins */
extern u8 strike_spin_b;               /* ovl+0x3E1C */
extern u16 strike_spin_a_angle;        /* ovl+0x3E1E */
extern u16 strike_spin_b_angle;        /* ovl+0x3E20 */
/* node numbers, set by Strike_Setup for the costume; each one is a variable of its own in retail */
extern u8 strike_arm_a;                /* ovl+0x3E22 */
extern u8 strike_arm_b;                /* ovl+0x3E23 */
extern u8 strike_hand_a;               /* ovl+0x3E24 the node that draws hand A, */
extern u8 strike_hand_a1;              /* ovl+0x3E25 and its three shapes */
extern u8 strike_hand_a2;              /* ovl+0x3E26 */
extern u8 strike_hand_a3;              /* ovl+0x3E27 */
extern u8 strike_hand_b;               /* ovl+0x3E28 */
extern u8 strike_hand_b1;              /* ovl+0x3E29 */
extern u8 strike_hand_b2;              /* ovl+0x3E2A */
extern u8 strike_hand_b3;              /* ovl+0x3E2B */
extern u8 strike_held_a;               /* ovl+0x3E2C what hand A can hold (Likely) */
extern u8 strike_held_b1;              /* ovl+0x3E2D the same for hand B, */
extern u8 strike_held_b2;              /* ovl+0x3E2E and a second one: the crack opens there */
extern u8 strike_part_first;           /* ovl+0x3E2F the node of body part 0, */
extern u8 strike_part_a;               /* ovl+0x3E30 of hand A's part, */
extern u8 strike_part_b;               /* ovl+0x3E31 and of hand B's */
extern Spark strike_spark[SPARKS];     /* ovl+0x3E38 */
/* the attack: two slots, so that a second one can start while the first still ends */
extern s16 strike_state[2];            /* ovl+0x4438 index into strike_state_fn */
extern s32 strike_elapsed[2];          /* ovl+0x4440 frames in this state */
extern s32 strike_duration[2];         /* ovl+0x4448 */
extern s32 strike_unused[2];           /* ovl+0x4450 only ever cleared */
extern Actor *strike_actor[4];         /* ovl+0x4458 attacker, its companion, target, its companion */
extern Shard strike_shard[2][RINGS][RING_SHARDS]; /* ovl+0x4468 one set for each slot */
extern u8 strike_stage_event;          /* ovl+0x4A68 1: stage 11 still has to answer the hit */
extern u8 strike_shown_a;              /* ovl+0x4A69 the node each hand shows */
extern u8 strike_shown_b;              /* ovl+0x4A6A */

/* ---- routines, in retail's order ---- */
void Strike_GetActors(Actor *a, Actor **out);            /* ovl+0x0010 */
void Strike_SwapActors(Actor **actors);                  /* ovl+0x008C */
void Strike_AttackReset(Actor *a);                       /* ovl+0x00B0 */
void Strike_AttackStart(Actor *a, int frames, int value); /* ovl+0x0128 */
void Strike_AttackUpdate(Actor *a);                      /* ovl+0x0210 */
int Strike_AttackIdle(Actor *a, int slot);               /* ovl+0x02EC state 0 */
int Strike_AttackCrack(Actor *a, int slot);              /* ovl+0x02F4 state 1 */
int Strike_AttackJudge(Actor *a, int slot);              /* ovl+0x04F4 state 2 */
int Strike_AttackShatter(Actor *a, int slot);            /* ovl+0x072C state 3 */
int Strike_AttackWait(Actor *a, int slot);               /* ovl+0x08BC state 4 */
int Strike_AttackEnd(Actor *a, int slot);                /* ovl+0x0938 state 5 */
int Strike_AttackCounter(Actor *a, int slot);            /* ovl+0x0954 state 6 */
int Strike_CrackDraw(Actor *a, int time);                /* ovl+0x0B88 */
int Strike_SparksDraw(void);                             /* ovl+0x1030 */
int Strike_SparkSpawn(SVECTOR *at);                      /* ovl+0x1158 */
int Strike_ShardsInit(u16 *centre, int slot);            /* ovl+0x1208 */
int Strike_ShardsDraw(int slot);                         /* ovl+0x1724 */
int Strike_ShardsScatter(s16 ring, int slot);            /* ovl+0x19EC */
void Strike_NodeMap(Actor *a);                           /* ovl+0x1A78 g_CharSetup[side][1] */
void Strike_ArmSpinA(Actor *a, int angle);               /* ovl+0x1C78 */
void Strike_ArmSpinB(Actor *a, int angle);               /* ovl+0x1CDC */
void Strike_PaletteRowA(Actor *a, int version);          /* ovl+0x1D40 */
void Strike_PaletteRowB(Actor *a, int version);          /* ovl+0x1DF0 */
void Strike_Event(Actor *a, unsigned code);              /* ovl+0x1EA0 g_ActorEventHandlers[side][1] */
void Strike_AttackEvent(Actor *a, int value, int frames); /* ovl+0x2840 g_CharAttackEventTable[side][1] */
void Strike_PrePose(Actor *a);                           /* ovl+0x2868 g_CharPrePoseTable[side][1] */
void Strike_PostPose(Actor *a);                          /* ovl+0x2870 g_CharPostPoseTable[side][1] */
void Strike_Setup(Actor *a);                             /* ovl+0x2958 g_CharInit[side][1] */

#endif
